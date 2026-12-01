import { ArrowLeftIcon, ChevronRightIcon, ExternalLinkIcon, LockIcon } from '@lucide/solid'
import { createEffect, createMemo, createSignal, For, onCleanup, Show } from 'solid-js'
import { Markdown } from '@/components/markdown/markdown.solid.tsx'
import { Button } from '@/components/ui/button.solid.tsx'
import { Collapsible, CollapsibleContent, CollapsibleTrigger } from '@/components/ui/collapsible.solid.tsx'
import { Dialog, DialogContent, DialogDescription, DialogTitle } from '@/components/ui/dialog.solid.tsx'
import {
  actionRef,
  api,
  errorMessage,
  refreshModels,
  ROOT,
  runCommand,
  useAction,
  useDialog,
  usePageVisible,
  useModels,
  useNow,
  writerNow,
  writingAs,
  type ConversationSummary,
  type ModelsResponse,
} from '@/sdk/solid'
import { FEATURES } from '@/../../lib/families.shared.ts'
import { LogoutAction, SaveFamiliesAction } from '@/../../extensions/models/refs.ts'
import type { FamiliesView, FamilyView } from '@/../../extensions/models/refs.ts'
import { ModelSelect, refreshFamilies, runsOn, useFamilies } from '@/../../extensions/models/ui.solid.tsx'
import { strings, type Strings } from './strings.ts'
import type { Release, UpdateState } from './update.ts'

type Provider = ModelsResponse['providers'][number]
type Model = ModelsResponse['models'][number]

/** `today` and `week` count days from `counting`, when the Studio began; `total` is all Pi priced, before it too. */
type Spend = { today: number; week: number; total: number; counting?: string; unsaved?: string }
const SpendAction = actionRef<null, Spend>('studio', 'spend')
const AboutAction = actionRef<null, { ultimate: string; pet: string }>('studio', 'about')
type RegisteredStick = { id: string; name: string; state: string; seen?: number }
const StickAction = actionRef<null, { sticks: RegisteredStick[] }>('studio', 'status')
const ReleaseAction = actionRef<null, Release>('studio', 'release')
const UpdateAction = actionRef<null, UpdateState>('studio', 'update')
const UpdateStatusAction = actionRef<null, UpdateState>('studio', 'updateStatus')

/** The providers with a login here, once the model list has loaded (undefined until then). */
export function useConnected() {
  const models = useModels()
  return createMemo(() => models()?.providers.filter((provider) => provider.status.configured))
}

const HOLD = 3000

/**
 * The quiet way in: held for 3 seconds with a finger or the mouse, it opens Grown-ups, filling up meanwhile. A tap, or
 * a click with no finger behind it (a keyboard, an agent), only says to hold it. Open, the same button is Back to the
 * Studio: the finger that held it lifts on it, and that release's click must not go straight back. One finger holds
 * (the primary pointer); it lets go by lifting, by being cancelled, or by sliding off the button: a touch keeps sending
 * its moves to the button it began on (implicit capture), so leaving is told by its coordinates, not pointerleave.
 */
export function GrownupsGate(props: { open: boolean; onOpen: () => void; onBack: () => void; text: Strings }) {
  const [holding, setHolding] = createSignal(false)
  const [hint, setHint] = createSignal(false)
  let timer: ReturnType<typeof setTimeout> | undefined
  let opened = false
  let held: { pointer: number; rect: DOMRect } | undefined
  const release = () => {
    clearTimeout(timer)
    held = undefined
    setHolding(false)
  }
  const lets = (event: PointerEvent) => {
    if (event.pointerId === held?.pointer) release()
  }
  onCleanup(release)
  createEffect(hint, (shown) => {
    if (!shown) return undefined
    const hide = setTimeout(() => setHint(false), 2500)
    return () => clearTimeout(hide)
  })
  return (
    <span class="studio-gate">
      <Show when={hint()}>
        <span aria-live="polite" class="studio-gate-hint">
          {props.text.holdForThree}
        </span>
      </Show>
      <Button
        aria-label={props.open ? props.text.backToStudio : props.text.grownups}
        class={props.open ? 'studio-chip studio-back' : 'studio-gate-button'}
        data-holding={holding() ? '' : undefined}
        onClick={() => {
          if (opened) opened = false // the release that ends a finished hold
          else if (props.open) props.onBack()
          else setHint(true)
        }}
        onContextMenu={(event: MouseEvent) => event.preventDefault()}
        onPointerCancel={lets}
        onPointerDown={(event: PointerEvent) => {
          if (!event.isPrimary) return // a second finger neither holds nor lets go
          opened = false
          if (event.button !== 0 || props.open) return
          release()
          held = { pointer: event.pointerId, rect: (event.currentTarget as HTMLElement).getBoundingClientRect() }
          setHint(false)
          setHolding(true)
          timer = setTimeout(() => {
            release()
            opened = true
            props.onOpen()
          }, HOLD)
        }}
        onPointerLeave={lets}
        onPointerMove={(event: PointerEvent) => {
          if (event.pointerId !== held?.pointer) return
          const { left, right, top, bottom } = held.rect
          const { clientX: x, clientY: y } = event
          if (x < left || x > right || y < top || y > bottom) release()
        }}
        onPointerUp={lets}
        size={null}
        variant={null}
      >
        <Show fallback={<ArrowLeftIcon class="size-4" />} when={!props.open}>
          <LockIcon class="size-3.5" />
        </Show>
        {props.open ? props.text.backToStudio : props.text.grownups}
      </Button>
    </span>
  )
}

/** How a provider's login came about, in a parent's words. */
function loginKind(provider: Provider) {
  if (provider.isUsingSubscription) return 'Subscription'
  switch (provider.status.source) {
    case 'stored':
      return 'Logged in here'
    case 'models_json_key':
    case 'models_json_command':
      return 'Set up with the Studio itself'
    case 'environment':
      return 'From the computer’s environment'
  }
  return 'Connected'
}

function ProviderRow(props: { provider: Provider }) {
  const [confirming, setConfirming] = createSignal(false)
  const [error, setError] = createSignal<string>()
  // Pi names a provider by its first login ("OpenRouter OAuth", "Anthropic (Claude Pro/Max)"), which needn't be the
  // one used; one from models.json is only "API key".
  const name = () => props.provider.name.replace(/\s*(OAuth|API key)$/, '') || props.provider.id
  const logout = async () => {
    setError(undefined)
    try {
      await api.action(LogoutAction, { provider: props.provider.id })
      await refreshModels()
    } catch (failure) {
      setError(errorMessage(failure))
      setConfirming(false)
    }
  }
  return (
    <li class="grownups-provider">
      <span class="grownups-dot" />
      <span class="min-w-0 flex-1">
        <span class="block font-semibold">{name()}</span>
        <span class="grownups-meta">{error() ?? `${loginKind(props.provider)} · ${props.provider.id}`}</span>
      </span>
      <Show when={props.provider.status.source === 'stored'}>
        <Show
          fallback={
            <Button
              aria-label={`Log out of ${name()}`}
              class="grownups-quiet"
              onClick={() => setConfirming(true)}
              size={null}
              variant={null}
            >
              Log out
            </Button>
          }
          when={confirming()}
        >
          <Button
            aria-label={`Keep ${name()}`}
            class="grownups-quiet"
            onClick={() => setConfirming(false)}
            size={null}
            variant={null}
          >
            Keep
          </Button>
          <Button
            aria-label={`Log out of ${name()} now`}
            class="grownups-quiet grownups-danger"
            data-agent-confirm={`Logs the Studio out of ${name()}: the helpers stop until it is connected again.`}
            onClick={logout}
            size={null}
            variant={null}
          >
            Log out now
          </Button>
        </Show>
      </Show>
    </li>
  )
}

/**
 * Whether this page runs on the Studio's own computer, where what the browser sends stays on loopback. The Studio is
 * plain HTTP on the home network, and the login dialog sends a typed key in its answer, so it is offered only here.
 */
const onStudioComputer = ['localhost', '127.0.0.1', '[::1]'].includes(location.hostname)

/** Where to connect an account instead, in the parent's words: this Studio as its own computer opens it. */
function KeyOffTheWifi(props: { text: Strings }) {
  return (
    <>
      {props.text.wifiNoteBefore}
      <b class="whitespace-nowrap">http://localhost{location.port ? `:${location.port}` : ''}</b>{props.text.wifiNoteAfter}
    </>
  )
}

/**
 * Off the Studio's computer, upstream's login dialog (`models.login`) never gets to ask for a key: however it opens
 * (the palette's "Log in to a provider", the model picker, the composer's hint), it is closed at once, which cancels
 * its flow, and this note says where to connect instead. On the Studio's computer it is nothing at all.
 */
export const KeyStaysHome = onStudioComputer ? () => null : SendToStudioComputer

function SendToStudioComputer(props: { text: Strings }) {
  const [login, setLogin] = useDialog('models.login')
  const [noted, setNoted] = createSignal(false)
  createEffect(login, (open) => {
    if (!open) return
    writingAs('app', () => setLogin(false))
    setNoted(true)
  })
  return (
    <Dialog onOpenChange={setNoted} open={noted()}>
      <DialogContent class="studio-keynote" showCloseButton={false}>
        <DialogTitle class="grownups-h2">{props.text.connectOnComputer}</DialogTitle>
        <DialogDescription>
          <KeyOffTheWifi text={props.text} />
        </DialogDescription>
        <Button class="grownups-primary self-end" onClick={() => setNoted(false)} size={null} variant={null}>
          {props.text.ok}
        </Button>
      </DialogContent>
    </Dialog>
  )
}

function Account() {
  const connected = useConnected()
  return (
    <section aria-labelledby="grownups-account" class="grownups-card">
      <h2 class="grownups-h2" id="grownups-account">
        Model account
      </h2>
      <p class="grownups-lead">The helpers think with your own model account, and each message is charged to it.</p>
      <Show
        fallback={
          <p class="grownups-empty">
            Nothing is connected yet, so Bun-Bun can’t answer. Connect an account to get started.
          </p>
        }
        when={connected()?.length}
      >
        <ul class="grownups-providers">
          <For each={connected()} keyed={(provider) => provider.id}>
            {(provider) => <ProviderRow provider={provider()} />}
          </For>
        </ul>
      </Show>
      <Show
        fallback={
          <p class="grownups-empty">
            <KeyOffTheWifi text={strings.en} />
          </p>
        }
        when={onStudioComputer}
      >
        <Button
          class="grownups-primary"
          onClick={() => runCommand('auth.login')}
          size={null}
          variant={null}
        >
          Connect an account
        </Button>
      </Show>
      <div class="grownups-tip">
        <p>
          <b>We recommend OpenRouter:</b> pay as you go, and you can set a credit limit on the key.{' '}
          <Button
            aria-label="Create an OpenRouter key"
            class="grownups-link"
            render={(link) => (
              <a {...link} href="https://openrouter.ai/settings/keys" rel="noreferrer" target="_blank">
                Create a key <ExternalLinkIcon class="size-3.5" />
              </a>
            )}
            size={null}
            variant={null}
          />
        </p>
        <p class="grownups-meta">
          A ChatGPT or Claude subscription works too: pick it under Connect an account
          {onStudioComputer ? '' : ' on the Studio’s computer'}.
        </p>
        <p class="grownups-meta">
          Stored keys are never sent to a browser. A key you type goes from that browser to the Studio, so do it on the
          Studio’s computer.
        </p>
      </div>
    </section>
  )
}

const LEVELS = ['off', 'minimal', 'low', 'medium', 'high', 'xhigh', 'max'] as const
type Level = (typeof LEVELS)[number]

/**
 * The family's thinking level on its new model, as Pi clamps it (`clampThinkingLevel` in @earendil-works/pi-ai's
 * models.js, mirrored: importing it would pull pi-ai's provider runtime into the page): kept when the model has it,
 * else the first level it has at or above it, else the nearest below. `thinkingLevels` is Pi's supported list.
 */
function fit(level: Level | undefined, model: Model | undefined): Level | undefined {
  if (!level || !model) return level
  const offered: Level[] = model.reasoning ? model.thinkingLevels : ['off']
  if (offered.includes(level)) return level
  const at = LEVELS.indexOf(level)
  return (
    LEVELS.slice(at).find((each) => offered.includes(each)) ??
    LEVELS.slice(0, at).findLast((each) => offered.includes(each)) ??
    offered[0] ??
    'off'
  )
}

/** What a parent chooses: the helpers (Bun-Bun and its builders run on `default`) and the quick jobs. */
const CHOICES = [
  { name: 'Helpers', detail: 'Bun-Bun and its builders', families: ['default'] },
  { name: 'Quick jobs', detail: 'Short, simple tasks', families: ['fast', 'tiny'] },
] as const

function Models(props: { bunbun?: ConversationSummary['id'] }) {
  const families = useFamilies()
  const models = useModels()
  const connected = useConnected()
  const [saved, setSaved] = createSignal<string>()
  const [error, setError] = createSignal<string>()
  // A save and the refresh after it: both pickers wait, so the next choice builds on the families as saved.
  const [saving, setSaving] = createSignal(false)
  createEffect(saved, (shown) => {
    if (!shown) return undefined
    const hide = setTimeout(() => setSaved(undefined), 4000)
    return () => clearTimeout(hide)
  })
  const runsOnOf = (name: string) => {
    const family = families()?.families.find((each) => each.name === name)
    return family && runsOn(family)
  }
  /** Saves every family as it is, with the choice's moved to `model`; Bun-Bun takes the helpers' model at once. */
  async function choose(view: FamiliesView, choice: (typeof CHOICES)[number], model: string) {
    if (saving()) return
    const who = writerNow() // whoever picked it, for the writes after the first await
    setError(undefined)
    setSaved(undefined)
    const info = models()?.models.find((each) => `${each.provider}/${each.id}` === model)
    // The picker lists every provider's models when searched; one without a login here would leave the helpers stuck.
    if (!info?.available) {
      setError('Connect an account for this model first')
      return
    }
    const specs = Object.fromEntries(
      view.families.map((each) => [each.name, { model: each.model, thinking: each.thinking, color: each.color }]),
    )
    const thinkingOf = (each: FamilyView) => each.thinking ?? (each.model ? undefined : each.followsThinking)
    for (const name of choice.families) {
      const current = view.families.find((each) => each.name === name)
      if (current) specs[name] = { ...specs[name], model, thinking: fit(thinkingOf(current), info) }
    }
    setSaving(true)
    try {
      try {
        await api.action(SaveFamiliesAction, {
          families: specs,
          assign: Object.fromEntries(Object.entries(view.assign).filter(([id]) => Object.hasOwn(FEATURES, id))),
          unpin: [],
        })
      } catch (failure) {
        setError(`Nothing changed: ${errorMessage(failure)}`)
        return
      }
      const done = `${choice.name} now run on ${info.name}`
      const id = props.bunbun
      if (choice.families[0] === 'default' && id !== undefined) {
        const slash = model.indexOf('/')
        const thinkingLevel = specs.default?.thinking
        const change = { provider: model.slice(0, slash), modelId: model.slice(slash + 1) }
        try {
          await writingAs(who, () => api.configure({ model: change, ...(thinkingLevel ? { thinkingLevel } : {}) }, id))
        } catch (failure) {
          setError(`${done} for new builders, but Bun-Bun keeps its model for now: ${errorMessage(failure)}`)
          return
        }
      }
      setSaved(`Saved: ${done}.`)
    } finally {
      await refreshFamilies()
      setSaving(false)
    }
  }
  return (
    <section aria-labelledby="grownups-models" class="grownups-card">
      <h2 class="grownups-h2" id="grownups-models">
        Models
      </h2>
      <p class="grownups-lead">Bigger models build better games and cost more per message.</p>
      <For each={CHOICES}>
        {(choice) => (
          <div class="grownups-choice" data-saving={saving() ? '' : undefined} inert={saving()}>
            <span class="min-w-0">
              <span class="block font-semibold">{choice.name}</span>
              <span class="grownups-meta">{choice.detail}</span>
            </span>
            <Show fallback={<span class="grownups-meta">Loading…</span>} when={families()}>
              {(view) => (
                <ModelSelect
                  class="grownups-select"
                  name={choice.name}
                  onChange={(model) => (model ? void choose(view(), choice, model) : undefined)}
                  placeholder="Pick a model"
                  value={runsOnOf(choice.families[0])}
                />
              )}
            </Show>
          </div>
        )}
      </For>
      <p aria-live="polite" class="grownups-meta">
        <Show
          fallback={
            <Show
              fallback="Bun-Bun and new builders switch right away; work already started finishes on its model."
              when={connected()?.length === 0}
            >
              Connect an account first: then its models show here.
            </Show>
          }
          when={error() ?? saved()}
        >
          {(message) => <span class={error() ? 'text-error' : 'grownups-saved'}>{message()}</span>}
        </Show>
      </p>
    </section>
  )
}

/** Dollars to the cent, and a fraction of a cent while it is that small (the first days are). */
const dollars = (value: number) =>
  value === 0 || value >= 0.01 ? `$${value.toFixed(2)}` : value < 0.001 ? '< $0.001' : `$${value.toFixed(3)}`
const dateOf = (day: string) =>
  new Date(`${day}T12:00:00`).toLocaleDateString(undefined, { month: 'short', day: 'numeric' })

function Spending() {
  const visible = usePageVisible()
  const spend = useAction(SpendAction, null, { every: () => (visible() ? 30_000 : undefined) })
  const connected = useConnected()
  const subscription = () => connected()?.some((provider) => provider.isUsingSubscription)
  const figures = () => {
    const data = spend.data()
    return data
      ? [
          { label: 'Today', value: data.today },
          { label: 'Last 7 days', value: data.week },
          { label: 'In all', value: data.total },
        ]
      : []
  }
  // Spending the days don't hold (older than a week, or from before the Studio counted days): say from when they do.
  const counted = () => {
    const data = spend.data()
    return data?.counting && data.total > data.week ? dateOf(data.counting) : undefined
  }
  return (
    <section aria-labelledby="grownups-spending" class="grownups-card">
      <h2 class="grownups-h2" id="grownups-spending">
        Spending
      </h2>
      <Show fallback={<p class="grownups-meta">Adding it up…</p>} when={spend.data()}>
        <dl class="grownups-figures">
          <For each={figures()}>
            {(figure) => (
              <div>
                <dt class="grownups-meta">{figure.label}</dt>
                <dd class="grownups-figure">{dollars(figure.value)}</dd>
              </div>
            )}
          </For>
        </dl>
      </Show>
      <p class="grownups-meta">
        <Show when={counted()}>{(day) => <>Days counted since {day()}. </>}</Show>
        About, as the Studio prices each message. Your provider’s bill is the real figure.
        <Show when={subscription()}>
          {' '}A subscription is billed as usual; this is what the same messages would cost per use.
        </Show>
      </p>
      <Show when={spend.data()?.unsaved}>
        <p class="grownups-meta">
          Couldn’t save the spending record; the figures here may reset after a restart.
        </p>
      </Show>
      <div class="grownups-warning">
        <p>
          <b>Anyone on your home Wi-Fi can open the Studio and use this account.</b> There’s no password: the
          Grown-ups button only keeps a child from wandering in here by accident.
        </p>
        <p>The credit limit you set on the key is the only cap on what it can spend.</p>
      </div>
    </section>
  )
}

/** The stick, in a parent's words. */
const STICK: Record<string, string> = {
  off: 'Waiting for its first hello',
  asleep: 'Asleep: it updates when woken',
  'wrong-pet': 'Its pet doesn’t match this stick',
  'needs-mac': 'Needs one update from a computer first',
  building: 'Building an update',
  sending: 'Sending an update',
  checking: 'Trying an update',
  'up-to-date': 'Up to date',
  'rolled-back': 'The newest game failed on it, so it kept the one before',
  'cant-build': 'The newest game doesn’t build for it yet',
  'cant-send': 'It didn’t take the newest game',
}

/** When an update ended, short: `Nov 29, 15:41`. */
const whenOf = (at: number) =>
  new Date(at).toLocaleString(undefined, { month: 'short', day: 'numeric', hour: '2-digit', minute: '2-digit' })

/**
 * The changelog's news for a parent: what it brings first, then its Breaking changes (what a builder may have to
 * change). The file's `# Changelog` and `## [Unreleased]` headings say nothing to them; `## [0.3.0] - 2026-12-01`
 * reads as "Version 0.3.0".
 */
function tidyNews(news: string) {
  const out: string[] = []
  let later: string[] = [] // the current version's breaking changes
  let into = out
  for (const line of news.split('\n')) {
    if (/^#\s/.test(line) || /^##\s+\[Unreleased\]/i.test(line)) continue
    if (/^##\s/.test(line)) {
      out.push(...later, '', line.replace(/^##\s+\[([^\]]+)\].*$/, '## Version $1'))
      later = []
      into = out
    } else if (/^###\s/.test(line)) {
      into = /breaking/i.test(line) ? later : out
      into.push('', line)
    } else into.push(line)
  }
  return [...out, ...later].join('\n').trim()
}

/** What the new version brings, clipped to a few lines until asked for all of it. */
function News(props: { text: string }) {
  const [all, setAll] = createSignal(false)
  const text = () => tidyNews(props.text)
  const long = () => text().split('\n').filter((line) => line.trim()).length > 7 || text().length > 600
  return (
    <Show fallback={<p class="grownups-meta">It came without notes.</p>} when={text()}>
      <div class="grownups-news" data-clipped={long() && !all() ? '' : undefined}>
        <Markdown text={text()} />
      </div>
      <Show when={long()}>
        <Button class="grownups-link" onClick={() => setAll(!all())} size={null} variant={null}>
          {all() ? 'Show less' : 'Show everything it brings'}
        </Button>
      </Show>
    </Show>
  )
}

/** Where to update instead, off the Studio's computer. */
function UpdateOffTheWifi() {
  return (
    <p class="grownups-empty">
      Updating is done on the computer the Studio runs on: open{' '}
      <b class="whitespace-nowrap">http://localhost{location.port ? `:${location.port}` : ''}</b> there.
    </p>
  )
}

/** A check is running: what it does now, and that the family’s game stays as it is until the end. */
function Updating(props: { state: UpdateState }) {
  const now = useNow(15_000)
  const since = () => {
    const minutes = props.state.at ? Math.floor((now() - props.state.at) / 60_000) : 0
    return minutes < 1 ? 'just now' : minutes === 1 ? '1 minute ago' : `${minutes} minutes ago`
  }
  return (
    <>
      <div aria-live="polite" class="grownups-running">
        <span aria-hidden="true" class="grownups-spinner" />
        <span class="min-w-0">
          <b class="block">Updating the family’s game…</b>
          <span class="grownups-meta">
            {props.state.step ?? 'Starting'} · started {since()}
          </span>
        </span>
      </div>
      <p class="grownups-meta">
        It takes a few minutes to check every stick. Keep playing: the game changes only after all checks pass. You can close this page meanwhile.
      </p>
    </>
  )
}

/** Green: the family’s game has the release. */
function Updated(props: { state: UpdateState }) {
  const already = () => props.state.before === props.state.after
  return (
    <div class="grownups-outcome" data-tone="green">
      <p class="grownups-outcome-title">
        {already() ? 'The family’s game already had the newest version' : 'The family’s game has the new version'}
      </p>
      <p class="grownups-meta">
        <Show fallback={<>version {props.state.after}</>} when={!already() && props.state.before}>
          version {props.state.before} → {props.state.after}
        </Show>
        <Show when={props.state.at}>{(at) => <> · {whenOf(at())}</>}</Show>
      </p>
      <Show when={!already()}>
        <p>The sticks get it the next time they’re awake.</p>
      </Show>
    </div>
  )
}

const SHOWN_FAILURES = 5

/** Red: nothing changed, what broke, and a builder to fix it. */
function NotUpdated(props: { state: UpdateState }) {
  const failures = () => props.state.failures ?? []
  const [all, setAll] = createSignal(false)
  const shown = () => (all() ? failures() : failures().slice(0, SHOWN_FAILURES))
  const [sent, setSent] = createSignal(false)
  const [error, setError] = createSignal<string>()
  const askBuilder = async () => {
    setError(undefined)
    const release = props.state.release ? ` (new version ${props.state.release}, the family’s game at ${props.state.before})` : ''
    const text = `🔧 A grown-up asks: please fix the StickPets update${release}. Update was red:\n${failures()
      .map((failure) => `- ${failure}`)
      .join('\n')}`
    try {
      await api.submit(text, undefined, ROOT)
      setSent(true)
    } catch (failure) {
      setError(`Couldn’t reach Bun-Bun: ${errorMessage(failure)}`)
    }
  }
  return (
    <div class="grownups-outcome" data-tone="red">
      <p class="grownups-outcome-title">Your game wasn’t changed</p>
      <p>
        The update stopped at a problem. The last version is still ready to play.
        <Show when={props.state.at}>{(at) => <span class="grownups-meta">{whenOf(at())}</span>}</Show>
      </p>
      <Show when={failures().length}>
        <ul class="grownups-failures">
          <For each={shown()}>{(failure) => <li>{failure}</li>}</For>
        </ul>
        <Show when={failures().length > SHOWN_FAILURES}>
          <Button class="grownups-link" onClick={() => setAll(!all())} size={null} variant={null}>
            {all() ? 'Show fewer' : `Show all ${failures().length}`}
          </Button>
        </Show>
      </Show>
      <Show
        fallback={
          <Button class="grownups-primary" onClick={askBuilder} size={null} variant={null}>
            Fix it with a builder
          </Button>
        }
        when={sent()}
      >
        <p class="grownups-saved" role="status">
          Sent to Bun-Bun. A builder will fix it and bring the new version in; you’ll see it working in her Friends.
        </p>
      </Show>
      <Show when={error()}>{(message) => <p class="text-error">{message()}</p>}</Show>
      <Show when={!sent()}>
        <p class="grownups-meta">Bun-Bun sends a builder to fix what broke and bring the new version in.</p>
      </Show>
      <Show when={props.state.log}>
        {(log) => (
          <Collapsible class="grownups-log">
            <CollapsibleTrigger class="grownups-log-trigger">
              <ChevronRightIcon aria-hidden="true" class="size-4" />
              Technical details
            </CollapsibleTrigger>
            <CollapsibleContent>
              <pre>{log()}</pre>
            </CollapsibleContent>
          </Collapsible>
        )}
      </Show>
    </div>
  )
}

/**
 * The last result and what there is to get. The release is read only while no update runs (it refuses then), and
 * ignored while it is being fetched again, so a result never meets the release from before it.
 */
function Offer(props: { last: UpdateState; refresh: () => Promise<unknown> }) {
  const release = useAction(ReleaseAction, null, { on: () => props.last.at, onError: () => void props.refresh() })
  const known = () => (release.loading() || release.error() ? undefined : release.data())
  const behind = () => known()?.behind
  const red = () => props.last.phase === 'red' && !props.last.resolved // resolved: a builder brought that release in since
  const green = () => props.last.phase === 'green' && !behind() // >0: a newer one came after it
  const studio = () => known()?.studio ?? props.last.studio
  const start = async () => {
    await api.action(UpdateAction, null)
    await props.refresh()
  }
  return (
    <>
      <Show when={red()}>
        <NotUpdated state={props.last} />
      </Show>
      <Show when={green()}>
        <Updated state={props.last} />
      </Show>
      <Show
        fallback={
          <Show
            fallback={<p class="grownups-meta">Looking for a new version…</p>}
            when={release.error() && !release.loading()}
          >
            <p class="grownups-empty">Couldn’t look for a new version: {errorMessage(release.error())}</p>
            <Button class="grownups-quiet" onClick={() => release.refetch()} size={null} variant={null}>
              Look again
            </Button>
          </Show>
        }
        when={known()}
      >
        {(info) => (
          <Show
            fallback={
              <Show when={!green()}>
                <p class="grownups-current">
                  <span class="grownups-dot" />
                  Your game is up to date.
                </p>
              </Show>
            }
            when={info().behind > 0}
          >
            <div class="grownups-release">
              <p class="grownups-outcome-title">
                {red() ? 'The new version' : 'A new version is ready'}
                <Show when={info().date}>
                  {(date) => <span class="grownups-meta">from {dateOf(date())}</span>}
                </Show>
              </p>
              <News text={info().news} />
            </div>
            <Show fallback={<UpdateOffTheWifi />} when={onStudioComputer}>
              <Button
                class={red() ? 'grownups-quiet' : 'grownups-primary'}
                data-agent-confirm="Brings the new StickPets version into the family’s game: it changes only if every check passes."
                onClick={start}
                size={null}
                variant={null}
              >
                {red() ? 'Try the update again' : 'Update the family’s game'}
              </Button>
              <Show when={!red()}>
                <p class="grownups-meta">
                  Takes a few minutes. Everything your family made stays, and the family’s game changes only if every check
                  passes.
                </p>
              </Show>
            </Show>
          </Show>
        )}
      </Show>
      <Show when={studio() === 'newer'}>
        <p class="grownups-meta">
          The Studio program has an update too. Only its own computer can install it: run <code>studio/deploy</code>{' '}
          there.
        </p>
      </Show>
    </>
  )
}

function Update() {
  const visible = usePageVisible()
  const status = useAction(UpdateStatusAction, null, {
    every: (state) => (visible() ? (state?.phase === 'running' ? 2_000 : 60_000) : undefined),
  })
  return (
    <section aria-labelledby="grownups-update" class="grownups-card">
      <h2 class="grownups-h2" id="grownups-update">
        Update
      </h2>
      <p class="grownups-lead">New StickPets versions, brought into the family’s game. Everything your family made stays.</p>
      <Show fallback={<p class="grownups-meta">Looking for a new version…</p>} when={status.data()}>
        {(state) => (
          <Show fallback={<Updating state={state()} />} when={state().phase !== 'running'}>
            <Offer last={state()} refresh={() => status.refetch()} />
          </Show>
        )}
      </Show>
    </section>
  )
}

function About() {
  // A green update changes the game's version: read it again when one ends.
  const update = useAction(UpdateStatusAction, null)
  const about = useAction(AboutAction, null, { on: () => update.data()?.at })
  const visible = usePageVisible()
  const status = useAction(StickAction, null, { every: () => (visible() ? 10_000 : undefined) })
  const registered = () => status.data()?.sticks.filter((stick) => stick.id !== 'mine' || stick.seen !== undefined)
  const rows = () => [
    { label: 'Studio', value: about.data()?.ultimate ? `Ultimate ${about.data()?.ultimate}` : '…' },
    { label: 'Game', value: about.data()?.pet ? `version ${about.data()?.pet}` : '…' },
  ]
  return (
    <section aria-labelledby="grownups-about" class="grownups-card">
      <h2 class="grownups-h2" id="grownups-about">
        About
      </h2>
      <dl class="grownups-about">
        <For each={rows()}>
          {(row) => (
            <>
              <dt class="grownups-meta">{row.label}</dt>
              <dd>{row.value}</dd>
            </>
          )}
        </For>
        <Show when={registered()?.length} fallback={<><dt class="grownups-meta">Sticks</dt><dd>{registered() ? 'No stick has checked in yet' : '…'}</dd></>}>
          <For each={registered()} keyed={(stick) => stick.id}>
            {(stick) => <><dt class="grownups-meta">{stick().name}</dt><dd>{STICK[stick().state]}</dd></>}
          </For>
        </Show>
      </dl>
    </section>
  )
}

/** `bunbun`: Bun-Bun's conversation (builders.ts), whose model follows the helpers' choice at once. */
export function GrownupsPage(props: { bunbun?: ConversationSummary['id'] }) {
  return (
    <div class="grownups" lang="en">
      <div class="grownups-column">
        <Account />
        <Models bunbun={props.bunbun} />
        <Spending />
        <Update />
        <About />
      </div>
    </div>
  )
}

/** Over her chat when no model account is connected: Bun-Bun can't answer, and who can fix that. */
export function AskAGrownUp(props: { text: Strings }) {
  const connected = useConnected()
  return (
    <Show when={connected()?.length === 0}>
      <output class="studio-ask">
        <span class="text-[26px]">🔌</span>
        <span>
          {props.text.cantTalk}
          <b class="block">{props.text.askToConnect}</b>
        </span>
      </output>
    </Show>
  )
}
