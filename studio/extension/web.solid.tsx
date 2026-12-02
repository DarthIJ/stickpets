import { Gamepad2Icon, SparklesIcon } from '@lucide/solid'
import { createEffect, createMemo, createSignal, For, onCleanup, Show } from 'solid-js'
import type { Accessor } from 'solid-js'
import { Button } from '@/components/ui/button.solid.tsx'
import { SegmentedControl, SegmentedControlItem } from '@/components/ui/segmented-control.solid.tsx'
import {
  ComposerPlaceholder,
  Conversation,
  actionRef,
  api,
  cn,
  defineWebExtension,
  getConversation,
  provide,
  switchConversation,
  useAction,
  useConversationId,
  useConversations,
  useExternal,
  useNow,
  usePageVisible,
  type ConversationSummary,
} from '@/sdk/solid'
import type { Builders, Job, Step } from './builders.ts'
import { AskAGrownUp, GrownupsGate, GrownupsPage, KeyStaysHome } from './grownups.solid.tsx'
import { petLabel, sendReason, stepText, strings, studioLanguage, type SendReason } from './strings.ts'
import './studio.css'

const AboutAction = actionRef<null, { language: string; homePet: string }>('studio', 'about')
// Command and surface titles are registered as plain strings, so read the startup language before registering them.
// A second try covers a slow first start; after that the screen stays in English (the agents still speak the language).
const readAbout = () => api.action(AboutAction, null, { signal: AbortSignal.timeout(4000) }).catch(() => undefined)
const about = (await readAbout()) ?? (await readAbout())
const language = studioLanguage(about?.language)
const text = strings[language]
const cssContent = (value: string) => JSON.stringify(value).replaceAll('\\n', '\\a ')

type StickState =
  | 'off'
  | 'asleep'
  | 'needs-mac'
  | 'wrong-pet'
  | 'building'
  | 'sending'
  | 'checking'
  | 'up-to-date'
  | 'rolled-back'
  | 'cant-build'
  | 'cant-send'
type StickStatus = {
  state: StickState
  target?: string
  awake: boolean
  seen?: number // seconds since its last hello; none: it never said one
  preview?: 'this' | 'other'
  previewBy?: number
  send: { commit?: string; reason?: SendReason }
}
type NamedStick = StickStatus & { id: string; name: string; defaultName: boolean; pet: string; animal: string }
type Status = {
  phase: 'off' | 'building' | 'playing' | 'broken'
  generation: number // moves on with every start of the practice game
  log: string
  helper?: number
  pet: string
  animal: string
  sticks: NamedStick[]
}
const petName = (pet: string) => petLabel(text, pet)
const stickName = (stick: NamedStick) =>
  stick.defaultName ? (stick.id === 'mine' ? text.myStick : petName(stick.animal)) : stick.name

/** Her real stick, in her words: whether it has her newest game, and what to do when it doesn't. */
function stickText({ state, preview, previewBy }: StickStatus, builders: Builders, name?: string) {
  if (state === 'up-to-date' && preview) {
    const by = builderOf(builders, previewBy)
    const version = preview === 'this' ? text.stickThisVersion : text.stickOtherVersion
    return version(name, by.name, by.emoji)
  }
  return text.stickStatus[state](name)
}

/** When the stick last called the Studio, in her words. */
function seenText(seconds: number) {
  if (seconds < 60) return text.seenNow
  if (seconds < 2 * 60 * 60) return text.seenMinutes(Math.floor(seconds / 60))
  if (seconds < 2 * DAY / 1000) return text.seenHours(Math.floor(seconds / 3600))
  return text.seenDays(Math.floor(seconds / (DAY / 1000)))
}
const PlayAction = actionRef<{ pet: string } | { helper: number }, { phase: string }>('studio', 'play')
const StatusAction = actionRef<null, Status>('studio', 'status')
const SendAction = actionRef<{ commit: string; stick: string }, { sent: boolean; reason?: SendReason }>('studio', 'send')

// Who's who: Bun-Bun, and each job it hands off as its own forest animal with its step (builders.ts).
type Character = { emoji: string; name: string }
const BuildersAction = actionRef<null, Builders>('studio', 'builders')
const BUNBUN: Character = { emoji: '🐰', name: 'Bun-Bun' }
const NO_BUILDERS: Builders = { jobs: {}, friends: [], shelf: [] }
const builderOf = (builders: Builders, id?: number): Job =>
  (id !== undefined && builders.jobs[id]) || { emoji: '🦊', name: 'Builder Fox' }
const DAY = 24 * 60 * 60_000

/** Bun-Bun first, then the builder jobs the Studio lists (builders.ts), as conversations. */
function useFriends(builders: Accessor<Builders>) {
  const conversations = useConversations()
  return createMemo(() => {
    const byId = new Map<number, ConversationSummary>(conversations().map((c) => [c.id, c]))
    const { bunbun, friends } = builders()
    return [bunbun, ...friends].flatMap((id) => (id !== undefined && byId.get(id)) || [])
  })
}

/**
 * One friend, its look from its step (studio.css): working or putting its version in Practice, waiting for her to try
 * it, or quiet. A builder's step comes from builders.ts only; Bun-Bun, not a builder, is working while its chat is busy.
 */
function Friend(props: { conversation: ConversationSummary; shown: boolean; builders: Builders; now: number }) {
  const helper = () => props.conversation.id !== props.builders.bunbun
  const job = () => builderOf(props.builders, props.conversation.id)
  const who = () => (helper() ? job() : BUNBUN)
  const step = (): Step | undefined => (helper() ? job().step : props.conversation.busy ? 'working' : undefined)
  return (
    <Button
      aria-label={text.showChat(who().name, props.conversation.id)} // two jobs can share an animal
      class={cn('studio-friend', props.shown && 'studio-friend-shown', helper() && 'studio-helper')}
      data-step={step()}
      onClick={() => switchConversation(props.conversation.id)}
      size={null}
      variant={null}
    >
      <span class="studio-avatar">{who().emoji}</span>
      <span class="min-w-0">
        <span class="block truncate font-semibold">{who().name}</span>
        <span class="studio-friend-step">
          {!helper()
            ? props.conversation.busy
              ? text.working
              : text.yourHelper
            : (stepText(text, job(), props.now) ?? // where it is with her wish, else its job's name
              (props.conversation.label === 'coordinator'
                ? (props.conversation.title ?? '')
                : props.conversation.label)) // a job Bun-Bun ran itself: its name (its title is the start of its prompt)
          }
        </span>
      </span>
    </Button>
  )
}

function Friends(props: { builders: Builders }) {
  const friends = useFriends(() => props.builders)
  const shownId = useConversationId()
  const now = useNow(30_000) // a working builder's minutes move on between its changes
  return (
    <nav class="studio-friends">
      <h2 class="studio-heading">{text.friends}</h2>
      <For each={friends()} keyed={(conversation) => conversation.id}>
        {(conversation) => (
          <Friend
            builders={props.builders}
            conversation={conversation()}
            now={now()}
            shown={conversation().id === shownId()}
          />
        )}
      </For>
    </nav>
  )
}

/** Over a builder's chat: which animal it is and its job, so she knows whose work she reads. */
function ChatHead(props: { builders: Builders }) {
  const shownId = useConversationId()
  const conversations = useConversations()
  const shown = createMemo(() => {
    const conversation = conversations().find((c) => c.id === shownId())
    const who = conversation && props.builders.jobs[conversation.id]
    if (!who) return undefined
    const job = conversation.label === 'coordinator' ? conversation.title : conversation.label
    return { who, job }
  })
  return (
    <Show when={shown()}>
      {(head) => (
        <div class="studio-chat-head">
          <span class="studio-avatar">{head().who.emoji}</span>
          <span class="min-w-0">
            <span class="block font-semibold">{head().who.name}</span>
            <Show when={head().job}>
              <span class="block truncate text-[13px] opacity-70">{head().job}</span>
            </Show>
          </span>
        </div>
      )}
    </Show>
  )
}

/**
 * The practice game next to the Studio (its port + 1: 4801 beside 4800), and her real stick's last screen, at the door
 * it calls (port + 2).
 */
const nextTo = (offset: number) => `${location.protocol}//${location.hostname}:${Number(location.port) + offset}`
const practice = () => nextTo(1)
const realStick = () => nextTo(2)

/** Portrait, where the Play panel only shows when she opens it. */
function usePortrait() {
  const media = matchMedia('(max-width: 1000px)')
  return useExternal(
    () => media.matches,
    (changed) => {
      media.addEventListener('change', changed)
      return () => media.removeEventListener('change', changed)
    },
  )
}

/** The live screen: each picture asks for the next once it has loaded, while she can see it. Her real stick's is the
 * one it sent with its last hello, about once a minute: asked for every 10 s. */
function Screen(props: { playing: boolean; at: string; name: string; stick?: string }) {
  const [tick, setTick] = createSignal(0)
  // One picture waits at a time, so switching games doesn't start a second round.
  let timer: ReturnType<typeof setTimeout> | undefined
  const nextIn = (ms: number) => {
    clearTimeout(timer)
    timer = setTimeout(() => setTick((t) => t + 1), ms)
  }
  onCleanup(() => clearTimeout(timer))
  return (
    <Show fallback={<div class="studio-screen studio-screen-off" />} when={props.playing}>
      <img
        alt={props.name}
        class="studio-screen"
        onError={() => nextIn(props.stick ? 10_000 : 1000)}
        onLoad={() => nextIn(props.stick ? 10_000 : 120)}
        src={`${props.at}/screen.bmp?t=${tick()}${props.stick && props.stick !== 'mine' ? `&stick=${encodeURIComponent(props.stick)}` : ''}`}
      />
    </Show>
  )
}

/** A press while the game is off or restarting is lost, as on the stick: the screen shows nothing happened. */
const missed = (_error: unknown): undefined => undefined

/**
 * A big button on the stick: a tap presses, holding it a while is a long press. The press is sent from the kit's
 * click, so it is recorded as whoever pressed; a finger's down and up only decide whether it was a hold. A click with
 * no finger (a keyboard, an agent) is a tap.
 */
function StickButton(props: {
  label: string
  name: string
  tap: string
  hold?: string
  class: string
  at: string
}) {
  // Where and when the finger went down, then what its lifting chose: a press that began on the different game (the view
  // switched meanwhile) is dropped.
  let down: { at: string; time: number } | undefined
  let chosen: { at: string; key: string } | undefined
  const press = (key: string) => void fetch(`${props.at}/press?key=${key}`, { mode: 'no-cors' }).catch(missed)
  return (
    <Button
      aria-label={props.name}
      class={props.class}
      onClick={(event) => {
        const finger = event.detail > 0 ? chosen : undefined // a keyboard's or an agent's click is a tap
        chosen = undefined
        if (!finger) press(props.tap)
        else if (finger.at === props.at) press(finger.key)
      }}
      onPointerDown={(event) => {
        chosen = undefined
        down = event.button === 0 ? { at: props.at, time: Date.now() } : undefined // the primary button only
      }}
      onPointerUp={() => {
        const began = down
        down = undefined
        chosen = began && {
          at: began.at,
          key: props.hold && Date.now() - began.time > 600 ? props.hold : props.tap,
        }
      }}
      onPointerCancel={() => {
        down = chosen = undefined
      }}
      size={null}
      variant={null}
    >
      {props.label}
    </Button>
  )
}

function Play(props: { shown: boolean; builders: Builders }) {
  const status = useAction(StatusAction, null, { every: () => (props.shown ? 1500 : undefined) })
  const phase = () => status.data()?.phase ?? 'off'
  const conversations = useConversations()
  const helper = createMemo(() => conversations().find((c) => c.id === status.data()?.helper))
  const sticks = () => status.data()?.sticks ?? []
  const seenSticks = createMemo(() => sticks().filter((stick) => stick.seen !== undefined))
  const pets = createMemo(() => [...new Set(sticks().map((stick) => stick.pet))])
  const pet = () => status.data()?.pet ?? about?.homePet ?? 'starter'
  const animal = () => status.data()?.animal ?? pet()
  const [real, setReal] = createSignal(false)
  // A builder's version put in Practice is the one she'll want to try: show Practice, not the real stick, once for each
  // start (seen while building or later, since Play doesn't poll while she's in the chat).
  createEffect(
    () => (status.data()?.helper !== undefined ? status.data()?.generation : undefined),
    (generation) => void (generation !== undefined && setReal(false)),
  )
  const [pick, setPick] = createSignal('mine')
  const chosen = () => seenSticks().find((stick) => stick.id === pick()) ?? seenSticks()[0]
  const onStick = () => real() && !!chosen()
  const at = () => (onStick() ? realStick() : practice())
  const screenName = () => {
    const stick = onStick() && chosen()
    return stick ? text.stickScreen(stickName(stick)) : text.gameScreen(petName(animal()))
  }
  // Why her last press did nothing (Play moved on meanwhile, say), shown for a few seconds instead of the usual line.
  const [refused, setRefused] = createSignal<{ id: string; why: string }>()
  createEffect(refused, (result) => {
    if (!result) return undefined
    const timer = setTimeout(() => setRefused(undefined), 6000)
    return () => clearTimeout(timer)
  })
  // The version she was shown as sendable: the server turns it away when Play has moved on to another meanwhile.
  const send = async (stick: string, commit: string) => {
    const result = await api.action(SendAction, { stick, commit })
    setRefused(result.sent ? undefined : { id: stick, why: sendReason(text, result.reason) ?? text.tryAgain })
    void status.refetch()
  }
  // The family's game with a pet, or a builder's version from the shelf.
  const choose = async (game: { pet: string } | { helper: number }) => {
    await api.action(PlayAction, game)
    void status.refetch()
  }
  const shelf = createMemo(() => props.builders.shelf.map((id) => ({ ...props.builders.jobs[id], id })))
  const builder = () => builderOf(props.builders, status.data()?.helper)
  const sendSticks = () => sticks().filter((stick) => stick.pet === pet() && stick.send.reason !== 'off')
  const stickLine = () => {
    if (!status.data()) return ''
    const matching = seenSticks().find((stick) => stick.pet === pet())
    const target = onStick() ? chosen() : (matching ?? chosen())
    return target ? stickText(target, props.builders, target.id !== 'mine' ? stickName(target) : undefined) : text.stickStatus.off()
  }
  return (
    <aside class="studio-play">
      <h2 class="studio-heading">
        <Gamepad2Icon class="size-5" /> {text.play}
      </h2>
      <Show when={seenSticks().length > 0}>
        <SegmentedControl
          aria-label={text.whichGame}
          bind={[() => (onStick() ? 'stick' : 'practice'), (value) => setReal(value === 'stick')]}
          class="studio-tabs"
        >
          <SegmentedControlItem class="studio-tab" value="practice">
            {text.practice}
          </SegmentedControlItem>
          <SegmentedControlItem class="studio-tab" value="stick">
            📟 {text.myStick}
          </SegmentedControlItem>
        </SegmentedControl>
      </Show>
      <Show when={onStick() && seenSticks().length > 1}>
        <SegmentedControl aria-label={text.whichStick} bind={[() => chosen()?.id ?? 'mine', setPick]} class="studio-tabs">
          <For each={seenSticks()} keyed={(stick) => stick.id}>
            {(stick) => <SegmentedControlItem class="studio-tab" value={stick().id}>{stickName(stick())}</SegmentedControlItem>}
          </For>
        </SegmentedControl>
      </Show>
      <Show when={!onStick()}>
        <div aria-label={text.whichVersion} class="studio-row studio-shelf" role="group">
          <Button
            aria-pressed={status.data()?.helper === undefined ? 'true' : 'false'}
            class="studio-chip studio-shelf-chip"
            disabled={phase() === 'building'}
            onClick={() => choose({ pet: status.data()?.helper === undefined ? pet() : (about?.homePet ?? pet()) })}
            size={null}
            variant={null}
          >
            {text.myGame}
          </Button>
          <For each={shelf()} keyed={(job) => job.id}>
            {(job) => (
              <Button
                aria-label={text.playVersionOf(job().name, job().id)} // two jobs can share an animal
                aria-pressed={status.data()?.helper === job().id ? 'true' : 'false'}
                class="studio-chip studio-shelf-chip"
                disabled={phase() === 'building'}
                onClick={() => choose({ helper: job().id })}
                size={null}
                variant={null}
              >
                {job().emoji} {job().name}
              </Button>
            )}
          </For>
        </div>
      </Show>
      <Show when={!onStick() && pets().length > 1 && status.data()?.helper === undefined}>
        <SegmentedControl
          aria-label={text.whichPet}
          class="studio-tabs"
          value={pet()}
          onValueChange={(value) => { if (value && value !== pet()) void choose({ pet: value }) }}
        >
          <For each={pets()}>
            {(name) => <SegmentedControlItem class="studio-tab" value={name}>{petName(sticks().find((stick) => stick.pet === name)?.animal ?? name)}</SegmentedControlItem>}
          </For>
        </SegmentedControl>
      </Show>
      <div class="studio-stick">
        <Show when={!onStick()}>
          <StickButton at={at()} class="studio-side studio-side-b" hold="holdB" label="B" name={text.pressB} tap="b" />
        </Show>
        <Screen
          at={at()}
          name={screenName()}
          stick={onStick() ? chosen()?.id : undefined}
          playing={props.shown && (onStick() || phase() === 'playing')}
        />
        <Show when={!onStick() && phase() === 'building'}>
          <p class="studio-note">{text.buildingGame}</p>
        </Show>
        <Show when={!onStick() && phase() === 'broken'}>
          <p class="studio-note">{text.gameDidntStart}</p>
        </Show>
        <Show when={!onStick()}>
          <StickButton at={at()} class="studio-a" hold="holdA" label="A" name={text.pressA} tap="a" />
        </Show>
      </div>
      <Show
        fallback={
          <Show fallback={<p class="studio-version">{text.yourGame(petName(animal()))}</p>} when={status.data()?.helper}>
            <p class="studio-version">
              {text.builderVersion(builder().name, builder().emoji)}
              <Show when={helper()?.title}>
                <span class="block text-[13px] font-normal">{helper()?.title}</span>
              </Show>
            </p>
          </Show>
        }
        when={onStick()}
      >
        <Show when={chosen()}>
          {(stick) => (
            <p class="studio-version">
              📟 {stickName(stick())}
              <span class="block text-[13px] font-normal">{seenText(stick().seen ?? 0)}</span>
            </p>
          )}
        </Show>
      </Show>
      <Show when={!onStick()}>
        <div class="studio-row">
          <StickButton at={at()} class="studio-chip" label={text.shakeButton} name={text.shake} tap="shake" />
        </div>
      </Show>
      <Show when={!onStick()}>
        <For each={sendSticks()} keyed={(stick) => stick.id}>
          {(stick) => {
            const why = () => (refused()?.id === stick().id ? refused()?.why : undefined) ?? sendReason(text, stick().send.reason)
            return (
              <div class="studio-send">
                <Button
                  class="studio-chip"
                  disabled={stick().send.reason !== undefined}
                  onClick={() => {
                    const { id, send: { commit } } = stick()
                    return commit ? send(id, commit) : undefined
                  }}
                  size={null}
                  variant={null}
                >
                  {stick().id === 'mine' ? text.sendToMine : text.sendTo(stickName(stick()))}
                </Button>
                <Show when={why()}>
                  <p class="studio-send-why">{why()}</p>
                </Show>
              </div>
            )
          }}
        </For>
      </Show>
      <Show when={stickLine()}>
        <p class="studio-stick-status">{stickLine()}</p>
      </Show>
    </aside>
  )
}

function Studio() {
  const [playOpen, setPlayOpen] = createSignal(false)
  // Grown-ups in place of her screen, until Back: a page of this tab only, so a reload is the Studio again.
  const [grownups, setGrownups] = createSignal(false)
  const visible = usePageVisible()
  const portrait = usePortrait()
  const loaded = useAction(BuildersAction, null, { every: () => (visible() ? 3000 : undefined) })
  const builders = () => loaded.data() ?? NO_BUILDERS
  return (
    <div
      class="studio"
      lang={language}
      style={{ '--studio-greeting': cssContent(text.greeting), '--studio-retry': cssContent(text.thinkingAgain) }}
    >
      <header class="studio-top">
        <Show fallback={<span class="studio-title">{text.grownups}</span>} when={!grownups()}>
          <span class="studio-title">
            <SparklesIcon class="size-5" /> {text.studioTitle}
          </span>
          <Button
            class="studio-chip studio-play-toggle"
            onClick={() => setPlayOpen((open) => !open)}
            size={null}
            variant={null}
          >
            🎮 {playOpen() ? text.backToChat : text.play}
          </Button>
        </Show>
        <GrownupsGate onBack={() => setGrownups(false)} onOpen={() => setGrownups(true)} open={grownups()} text={text} />
      </header>
      <Show fallback={<GrownupsPage bunbun={builders().bunbun as ConversationSummary['id'] | undefined} />} when={!grownups()}>
        <div class={cn('studio-body', playOpen() && 'studio-body-playing')}>
          <Friends builders={builders()} />
          <main class="studio-chat">
            <ChatHead builders={builders()} />
            <AskAGrownUp text={text} />
            <Conversation variant="main" />
          </main>
          <Play builders={builders()} shown={visible() && (playOpen() || !portrait())} />
        </div>
      </Show>
    </div>
  )
}

export default defineWebExtension({
  // The composer asks her in Bun-Bun's words; the shell's own placeholder speaks to grown-up coders.
  provides: [provide(ComposerPlaceholder, () => () => text.prompt)],
  // Over the home network a typed key would cross the Wi-Fi in plain HTTP: login points to the Studio's computer.
  slots: { overlay: () => <KeyStaysHome text={text} /> },
  // Upstream's agent extension, which this one replaces, stops a run with Escape: the composer's hint says so.
  commands: [
    {
      id: 'agent.stop',
      title: text.stopRun,
      keys: 'escape',
      whileTyping: true,
      when: (context) => getConversation(context.conversationId).busy,
      run: (context) => api.abort(context.conversationId),
    },
  ],
  surfaces: [
    {
      id: 'agent',
      title: text.studio,
      icon: SparklesIcon,
      description: text.studioDescription,
      component: Studio,
    },
  ],
})
