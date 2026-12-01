/**
 * Bunny Studio's server side: lets the home network in at the Studio's address, runs the bunny game's simulator
 * for the Play panel (`play` rebuilds and restarts it, `status` says how that went), keeps the sticks on her
 * newest game through the door they call (stick.ts, door.ts), gives every agent the family's house rules, and
 * brings a new StickPets release into the family’s game (update.ts).
 */
import { execFileSync, spawn, type ChildProcess } from 'node:child_process'
import { cpSync, existsSync, mkdirSync, readFileSync, realpathSync, rmSync, writeFileSync } from 'node:fs'
import { homedir } from 'node:os'
import { basename, dirname, join } from 'node:path'
import { defineExtension, defineTool, section } from '@earendil-works/pi-durable'
import { num, obj, opt, str } from '@earendil-works/pi-schema'
import { sendReason, stepText, strings, type SendReason } from './strings.ts'
import { BACKGROUND_CONTEXT } from '@earendil-works/chord/context'
import { bunbunOf, builders } from './builders.ts'
import { openDoor } from './door.ts'
import { PET_ID, petWord, setupOf } from './pets.ts'
import { loadUpdate, release, startUpdate, stopUpdate, updateStatus, type Source, type Updater } from './update.ts'
import { newSpend, spendNow, watchSpend, type Spend, type SpendHarness } from './spend.ts'
import {
  buildQueue,
  commitOf,
  findStick,
  headOf,
  keepSticks,
  loadSticks,
  nameOf,
  newStick,
  pair,
  sendable,
  send as sendTo,
  startStick,
  stopStick,
  type News,
  type Stick,
} from './stick.ts'

type Host = {
  projectRoot: string
  home: string
  access: { allow(rule: { origin: string; verify(): { login: string; name?: string } }): () => void }
  resource<T>(key: string, create: () => T): T
  // A promise, always: the core boots only once each settles. `opened` is disposed when that open ends (a core
  // swap's release, a reload, shutdown).
  onOpen(callback: (opened: AsyncDisposableStack) => Promise<void>): void
  conversations(): Parameters<typeof builders>[0]
  extensions(): { name: string; enabled: boolean; facets: { server: boolean }; server?: { error?: string } }[]
  harness(): SpendHarness & {
    conversation(id: number, context: typeof BACKGROUND_CONTEXT): Promise<{
      submit(input: { type: 'input'; content: string; requestId: string; whenBusy: 'followUp' }, context: typeof BACKGROUND_CONTEXT): Promise<unknown>
    } | undefined>
  }
}
type Ctx = { host: Host; conversationId?: number }

type Phase = 'off' | 'building' | 'playing' | 'broken'
// `copy`: the checkout it plays, the family’s game or a helper's worktree with a change she hasn't said yes to yet.
type Play = {
  phase: Phase
  log: string
  child?: ChildProcess
  copy: string
  pet: string
  generation: number
  queue: Promise<void>
  brokenAt?: number
  lastExit?: string // how the last game that had been playing stopped, kept across its restart
  commit?: string // the version playing, as the stick names it: set once playing, when its files held still meanwhile
}

// The addresses the iPad opens the Studio at: anyone on the home network may (the owner's choice), so no login.
// And always the computer it runs on (http://localhost:4800), where a grown-up connects a model account: a key typed
// there stays on that computer instead of crossing the Wi-Fi.
const PORT = process.env.STUDIO_PORT || '4800'
const ORIGINS = [
  ...new Set([
    ...(process.env.STUDIO_ORIGINS ?? '').split(/\s+/).filter(Boolean),
    `http://localhost:${PORT}`,
    `http://127.0.0.1:${PORT}`,
  ]),
]
// The pet lives in the home volume, never in a checkout: `save` is hers, `preview` a copy a helper's version plays
// with, so a change she hasn't said yes to can't touch the pet. `sim.pid` names the running simulator's process
// group and when it started, so a reused number is never mistaken for it (start clears it with the container).
const BUNNY = join(homedir(), 'bunny')
const PIDFILE = join(BUNNY, 'sim.pid')
const BUILD_LIMIT = 10 * 60_000
const MAX_STICKS = 8 // besides hers

let play: Play
let sticks: Map<string, Stick>
let spend: Spend
let updater: Updater

// The family's own files, which the image never writes (studio/start only seeds them when missing): the house rules
// every agent gets, and the Studio's settings (`language`: en, es or it, for her screen and the agents' speech).
const FAMILY = join(homedir(), '.ultimate')
const LANGUAGES: Record<string, string> = { es: 'Spanish', it: 'Italian' }
function familySettings(): { language: string; pet: string } {
  try {
    const { language, pet } = JSON.parse(readFileSync(join(FAMILY, 'stickpets.json'), 'utf8'))
    return { language: Object.hasOwn(LANGUAGES, language) ? language : 'en',
      pet: typeof pet === 'string' && PET_ID.test(pet) ? pet : 'starter' }
  } catch {
    return { language: 'en', pet: 'starter' }
  }
}
function houseRules() {
  let rules = ''
  try {
    rules = readFileSync(join(FAMILY, 'house-rules.md'), 'utf8').trim()
  } catch {}
  const speech = LANGUAGES[familySettings().language]
  return [rules, speech && `Speak ${speech} with the child; code and commits stay in English.`].filter(Boolean).join('\n\n')
}

/** Enabled extensions whose server side failed to load, with why. */
const broken = (host: Host) =>
  host
    .extensions()
    .filter((e) => e.enabled && (e.server?.error || (e.facets.server && !e.server))) // a discovery error has no facets
    .map((e) => ({ name: e.name, error: e.server?.error ?? 'not loaded' }))

export default function studio(host: Host) {
  for (const origin of ORIGINS) host.access.allow({ origin, verify: () => ({ login: 'studio', name: 'Bunny Studio' }) })
  // One simulator for the core that serves: started when it opens, stopped before it lets go (a core swap prepares
  // the next core first, which waits for this). Kept across reloads of this file.
  play = host.resource('studio.play', () => {
    const state: Play = { phase: 'off', log: '', copy: '', pet: familySettings().pet, generation: 0, queue: Promise.resolve() }
    play = state // onOpen runs at once when the harness is already open, before this returns
    const end = async () => {
      state.generation++ // nothing queued starts after this
      await stop(state)
    }
    host.onOpen(async (opened) => {
      opened.defer(end)
      await start(host, realpathSync(host.projectRoot))
    })  // the open's stack also ends it at shutdown; a core swap's later close of the old core must not stop the new one's
    return state
  })
  // What the model calls cost, by day (spend.ts), counted by the serving core.
  spend = host.resource('studio.spend', () => {
    const state = newSpend()
    spend = state // as play's
    host.onOpen(async (opened) => watchSpend(state, host.harness(), opened))
    return state
  })
  play.pet ??= familySettings().pet // a simulator kept across a reload from before it tracked the pet
  // One update at a time, kept across reloads; a check still running stops with the core that serves.
  updater = host.resource('studio.update', () => {
    const state: Updater = { state: loadUpdate() }
    host.onOpen(async (opened) => {
      // Read when this core starts serving: what an earlier one left (one stopped mid-check reads as red).
      if (state.stopped || state.state.phase !== 'running') state.state = loadUpdate()
      opened.defer(() => stopUpdate(state))
    })
    return state
  })
  // The serving core owns one door and one build queue for all sticks. Close the door before stopping builds.
  host.onOpen(async (opened) => {
    const state = loadSticks(familySettings().pet)
    const enqueue = buildQueue()
    const game = realpathSync(host.projectRoot)
    sticks = state
    opened.defer(async () => { await Promise.all([...state.values()].map((stick) => stopStick(stick, stopGroup))) })
    const tell = (stick: Stick, news: News) => tellBunBun(host, stick, news)
    for (const stick of state.values()) startStick(stick, game, enqueue, tell)
    await openDoor(state, (mac, pet) => {
      // Open to any stick at home with a matching setup in the family’s game, and only a handful: each gets its own
      // checkout and builds in the Studio.
      if (state.size > MAX_STICKS || !setupOf(join(game, 'sticks3'), pet)) return undefined
      const stick = newStick(mac, pet)
      state.set(mac, stick)
      startStick(stick, game, enqueue, tell)
      return stick
    }, opened)
  })
  return defineExtension({
    name: 'studio',
    // The family's house rules (~/.ultimate/house-rules.md) and language, for every agent.
    sections: [section('house_rules', () => houseRules())],
    tools: [
      defineTool({
        name: 'builder_name',
        description:
          "Which forest animal a builder job is (each of Bun-Bun's jobs is its own: Builder Fox, Builder Badger, …), as " +
          'she sees it in the Studio, and where it is with her wish (working on it for how long, putting it in Practice, ' +
          'ready to try there): by its conversation `id`, or your own without one. Call it before naming a builder ' +
          'or saying how it is going; never guess.',
        parameters: obj({ id: opt(num()) }),
        replay: 'safe', // the animal is kept once given: asking again gives the same one
        async execute(input, api) {
          const id = input.id ?? Number(api.conversationId)
          const job = builders(host.conversations(), practice(host)).jobs[id]
          const step = job && stepText(strings.en, job)
          const text = job ? `${job.name} ${job.emoji}${step ? `: ${step}` : ''}` : `#${id} is not one of Bun-Bun's builder jobs`
          return { output: [{ type: 'text', text }] }
        },
      }),
      defineTool({
        name: 'send_to_stick',
        description: 'Send her landed game or a builder’s version now in Play to a stick by MAC, mine, or name. Pass the builder’s checkout as copy for a version she has tried in Play.',
        parameters: obj({ stick: str(), copy: opt(str()) }),
        replay: 'unsafe', // never send again on its own after a restart
        async execute(input) {
          const stick = findStick(sticks, input.stick)
          const game = realpathSync(host.projectRoot)
          const result = !stick ? unknownStick : input.copy === undefined
            ? await sendTo(stick, game, game, stick.pet, await commitOf(game, game))
            : checkout(host, input.copy) === play.copy ? await sendPlay(stick, game, play.commit) : { sent: false, reason: 'changed' as const }
          const text = result.sent ? `It’s ready for ${nameOf(stick!)}. It’ll go on the next time the stick says hello.` : sendReason(strings.en, result.reason) || 'Ask a grown-up to pair that stick first.'
          return { output: [{ type: 'text', text }] }
        },
      }),
      defineTool({
        name: 'name_stick',
        description: 'Give a stick a display name. Find the stick by its MAC, mine, or its current name (from Studio status).',
        parameters: obj({ stick: str(), name: str() }),
        replay: 'unsafe',
        async execute(input) {
          const stick = findStick(sticks, input.stick)
          const name = input.name.trim()
          if (!stick || !name) return { output: [{ type: 'text', text: stick ? 'Give the stick a name first.' : strings.en.sendReasons.unknownStick }] }
          stick.name = name
          keepSticks(sticks)
          return { output: [{ type: 'text', text: `I’ll call it ${name}.` }] }
        },
      }),
    ],
  })
}

/** The family’s game, or a registered worktree of her repository; its runner must stay inside it. Throws otherwise. */
function checkout(host: Host, path: string) {
  const fail = (): never => {
    throw new Error(`Not a copy of the family’s game: ${path}`)
  }
  if (!existsSync(path)) fail()
  const real = realpathSync(path)
  const root = realpathSync(host.projectRoot)
  if (real !== root) {
    const listed = execFileSync('git', ['-C', root, 'worktree', 'list', '--porcelain'], { encoding: 'utf8' })
    const worktrees = listed.split('\n').filter((line) => line.startsWith('worktree ')).map((line) => line.slice(9))
    if (!worktrees.some((tree) => existsSync(tree) && realpathSync(tree) === real)) fail()
  }
  const runner = join(real, 'sticks3/sim/run')
  if (!existsSync(runner) || !realpathSync(runner).startsWith(real + '/')) fail()
  return real
}

/** The conversation whose worktree `copy` is, or undefined for the family’s game. */
const helperOf = (host: Host, copy: string) =>
  copy && copy !== realpathSync(host.projectRoot) ? Number(basename(copy)) || undefined : undefined
/**
 * A stick kept a new version: Bun-Bun hears it once (by stick and version) and tells her, so "it's on your stick" is
 * news from the stick, not a promise. Only Studio words: a stick's own name comes from its hello. False when Bun-Bun
 * isn't there yet (the stick tells again on its next check).
 */
async function tellBunBun(host: Host, stick: Stick, { target, from }: News) {
  const bunbun = bunbunOf(host.conversations())
  const conversation = bunbun && (await host.harness().conversation(bunbun.id, BACKGROUND_CONTEXT))
  if (!conversation) return false
  const builder = from && builders(host.conversations(), practice(host)).jobs[helperOf(host, from) ?? -1]
  const which = stick.name ?? (stick.id === 'mine' ? 'My stick' : `The ${petWord(join(stick.game!, 'sticks3'), stick.pet)} stick`)
  const version = builder ? `${builder.name}’s version ${builder.emoji}` : 'the new version of the game'
  await conversation.submit({
    type: 'input', // she reads it in Bun-Bun's chat too
    content: `📟 ${which} has ${version} ✓`,
    requestId: `stick-kept:${stick.id}:${target}`,
    whenBusy: 'followUp',
  }, BACKGROUND_CONTEXT)
  console.log(`studio: told Bun-Bun ${stick.id} kept ${target.slice(0, 7)}`)
  return true
}

/** Whose version Play's practice game plays, and how far it got. */
const practice = (host: Host) => ({ helper: helperOf(host, play.copy), phase: play.phase })

/** When process `pid` started, in clock ticks since boot; undefined once it is gone. */
function startedAt(pid: number) {
  try {
    return readFileSync(`/proc/${pid}/stat`, 'utf8').split(') ')[1].split(' ')[19]
  } catch {
    return undefined
  }
}

/** Stops a process group (the simulator, or its build with every compiler under it) and waits until it is gone. */
async function stopGroup(pid: number) {
  const alive = () => {
    try {
      return process.kill(-pid, 0), true
    } catch {
      return false
    }
  }
  const settle = async () => {
    for (let i = 0; i < 50 && alive(); i++) await new Promise((r) => setTimeout(r, 100))
  }
  if (!alive()) return
  process.kill(-pid, 'SIGTERM')
  await settle()
  if (alive()) process.kill(-pid, 'SIGKILL'), await settle()
}

/** Stops whatever simulator is running: this core's child, and the one the pid file names if it is still that one. */
async function stop(state: Play) {
  if (existsSync(PIDFILE)) {
    const [pid, at] = readFileSync(PIDFILE, 'utf8').split(' ')
    if (Number(pid) && startedAt(Number(pid)) === at) await stopGroup(Number(pid))
    rmSync(PIDFILE, { force: true })
  }
  if (state.child?.pid) await stopGroup(state.child.pid)
  state.child = undefined
}

/** Builds the game from `copy` and runs it headless on :8133 (the LAN's :4801), after the one before has stopped. */
function start(host: Host, copy: string, pet = familySettings().pet, again = false) {
  const generation = ++play.generation
  const helper = helperOf(host, copy)
  Object.assign(play, { phase: 'building', log: '', copy, pet, commit: undefined })
  play.queue = play.queue.then(() => run(host, copy, generation, helper, pet, again)).catch((error) => {
    if (play.generation === generation) Object.assign(play, { phase: 'broken', log: String(error), brokenAt: Date.now() })
  })
}

/** `again`: the same session starting over after it stopped, so a helper's preview keeps its progress. */
async function run(host: Host, copy: string, generation: number, helper: number | undefined, pet: string, again: boolean) {
  await stop(play) // the simulator before, by pid file and child
  if (play.generation !== generation) return // a newer start is queued behind this one
  copy = checkout(host, copy) // checked when it launches: a worktree can go while it waited
  mkdirSync(BUNNY, { recursive: true })
  const project = join(copy, 'sticks3')
  const setup = setupOf(project, pet)
  if (!setup) throw new Error(`No stick setup for ${pet}`)
  const suffix = pet === familySettings().pet ? '' : `-${pet}`
  const mine = join(BUNNY, `save${suffix}`)
  // The pet from before the Studio kept it here (sim/run's default save folder in the family’s game).
  const before = join(realpathSync(host.projectRoot), 'sticks3/sim/save')
  if (!suffix && !existsSync(mine) && existsSync(before)) cpSync(before, mine, { recursive: true })
  const save = helper ? join(BUNNY, `preview${suffix}`) : mine
  if (helper && !(again && existsSync(save))) {
    rmSync(save, { recursive: true, force: true })
    if (existsSync(mine)) cpSync(mine, save, { recursive: true })
  }
  // The version it builds, taken before and after: a copy that changed meanwhile can't say which version it plays.
  const game = realpathSync(host.projectRoot)
  const version = () => commitOf(game, copy).catch(() => undefined)
  const built = await version()
  if (play.generation !== generation) return
  const child = spawn('nice', ['sim/run', '--serve'], {
    cwd: project,
    detached: true, // its own process group, so stopping it stops the build too
    stdio: ['ignore', 'pipe', 'pipe'],
    env: { ...process.env, STICK: setup, SIM_SAVE: save, SIM_PORT: '8133' },
  })
  const current = () => play.child === child && play.generation === generation
  Object.assign(play, { child, phase: 'building', log: '' })
  if (child.pid) writeFileSync(PIDFILE, `${child.pid} ${startedAt(child.pid)}`)
  const take = (chunk: Buffer | string) => void (play.log = (play.log + chunk).slice(-4000))
  child.stdout.on('data', take)
  child.stderr.on('data', take)
  let playingAt = 0
  const end = (code?: number | null, signal?: NodeJS.Signals | null) => {
    if (!current()) return
    const why = code === undefined ? 'it could not start' : (signal ?? `exit code ${code}`)
    if (code !== undefined) take(`\nThe game stopped: ${why}.\n`)
    if (existsSync(PIDFILE) && readFileSync(PIDFILE, 'utf8').startsWith(`${child.pid} `)) rmSync(PIDFILE)
    // A game that had been playing a while and stopped (killed, or crashed in play) starts again by itself; one that
    // can't get going stays broken, with its output, for a helper to fix.
    if (playingAt && Date.now() - playingAt > 60_000) {
      play.lastExit = `${new Date().toISOString()}: ${why}, after ${Math.round((Date.now() - playingAt) / 1000)} s of play`
      return start(host, copy, pet, true)
    }
    Object.assign(play, { phase: 'broken', child: undefined, brokenAt: Date.now() })
  }
  child.on('error', (error) => (take(String(error)), end()))
  child.on('exit', end)
  // Ready once its own server answers: the one before is gone, so nobody else holds the port.
  const until = Date.now() + BUILD_LIMIT
  while (current() && play.phase === 'building') {
    if (Date.now() > until) {
      take('\nThe build took too long.')
      await stopGroup(child.pid!)
      return
    }
    const answered = await fetch('http://127.0.0.1:8133/state', { signal: AbortSignal.timeout(500) }).then(
      (response) => response.ok,
      () => false,
    )
    if (answered && current()) {
      ;(play.phase = 'playing'), (playingAt = Date.now())
      const after = await version()
      if (current() && built === after) play.commit = built
    } else await new Promise((r) => setTimeout(r, 1000))
  }
}

export const actions = {
  /**
   * Enabled extensions whose server side failed to load, with why, and those that run (studio/doctor; a failed web
   * side shows a card).
   */
  async health(_args: unknown, ctx: Ctx) {
    const running = ctx.host.extensions().filter((e) => e.enabled && e.facets.server && e.server && !e.server.error)
    return { broken: broken(ctx.host), running: running.map((e) => e.name) }
  },
  /**
   * What the model calls cost, as Pi prices them (Grown-ups): `today` and `week` (the last 7 days) from `counting` on,
   * the day the Studio began counting days; `total` is everything Pi has priced, from before that too.
   */
  async spend() {
    return spendNow(spend)
  },
  /** The Studio's language, the Ultimate commit it runs, and the pet's newest version. */
  async about(_args: unknown, ctx: Ctx) {
    const git = (cwd: string, ...args: string[]) => {
      try { return execFileSync('git', ['-C', cwd, ...args], { encoding: 'utf8' }).trim() } catch { return '' }
    }
    const { language, pet: homePet } = familySettings()
    return {
      language, homePet,
      ultimate: git('/opt/ultimate', 'rev-parse', '--short=8', 'HEAD'),
      pet: git(realpathSync(ctx.host.projectRoot), 'log', '-1', '--format=%h %cs'),
    }
  },
  /**
   * Rebuild the game and start it again. An agent passes `{ copy }`, its checkout, to put its change in the Play
   * panel. The "Try my changes" button passes `{ helper }`, whether she is looking at a helper: then it plays that
   * helper's version, or the family’s game once that version landed; looking at Bun-Bun, the copy played last while it is
   * still there, else the family’s game. Never another helper's version than the one she looks at.
   */
  async play(args: { copy?: string; helper?: boolean; pet?: string } | null, ctx: Ctx) {
    const { host } = ctx
    const root = realpathSync(host.projectRoot)
    const shown = ctx.conversationId ? join(host.home, 'worktrees', String(ctx.conversationId)) : ''
    const last = play.copy && existsSync(play.copy) ? play.copy : root
    const asked = args?.copy ?? (args?.helper ? (existsSync(shown) ? shown : root) : last)
    const copy = checkout(host, asked)
    const pet = args?.pet ?? familySettings().pet
    if (typeof pet !== 'string' || !PET_ID.test(pet)) throw new Error('Choose a pet')
    start(host, copy, pet)
    return { phase: play.phase, copy, pet }
  },
  /** How the game is doing, whose version it is (a helper's conversation), and the build's output when it broke. */
  async status(_args: unknown, ctx: Ctx) {
    // A helper's version that landed (its worktree is gone) gives way to the family’s game, which now has the change.
    const game = realpathSync(ctx.host.projectRoot)
    if (play.copy && !existsSync(play.copy)) start(ctx.host, game, play.pet)
    // Broken a while with her looking: try again (it may have been a one-off); a real fault breaks again, quickly.
    else if (play.phase === 'broken' && Date.now() - (play.brokenAt ?? 0) > 5 * 60_000) start(ctx.host, play.copy, play.pet, true)
    const { phase, copy, pet, commit, log, lastExit } = play
    const changed = phase === 'playing' && !!commit && copy === game && commit !== (await headOf(game).catch(() => undefined))
    const stickStatus = (stick: Stick) => ({
      state: stick.state,
      target: stick.target,
      awake: !!stick.awake,
      seen: stick.hello && Math.round((Date.now() - stick.hello.at) / 1000),
      // It follows a builder's version she sent: the one Play plays now, or another.
      preview: stick.chosen && stick.target === stick.chosen.target
        ? stick.chosen.target === commit && stick.pet === pet ? 'this' : 'other'
        : undefined,
      previewBy: stick.chosen?.from ? helperOf(ctx.host, stick.chosen.from) : undefined,
      send: withWhy(stick.state === 'off' || phase !== 'playing' ? sendable(stick, stick.pet, undefined)
        : !commit ? { reason: 'notReady' }
        : changed ? { commit, reason: 'changed' }
        : sendable(stick, pet, commit, copy)),
    })
    const list = [...sticks.values()].map((stick) => ({
      id: stick.id, mac: stick.mac, name: nameOf(stick), pet: stick.pet, petName: stick.petName, animal: petWord(join(game, 'sticks3'), stick.pet),
      defaultName: stick.name === undefined && (stick.id === 'mine' || stick.petName === undefined),
      firmware: stick.firmware, ...stickStatus(stick),
    }))
    return { phase, generation: play.generation, log: phase === 'broken' ? log.slice(-1500) : '', lastExit, pet, animal: petWord(join(copy || game, 'sticks3'), pet),
      helper: helperOf(ctx.host, copy), stick: stickStatus(sticks.get('mine')!), sticks: list }
  },
  /** Bun-Bun, each builder job's forest animal and step, and the jobs Friends lists (builders.ts). */
  async builders(_args: unknown, ctx: Ctx) {
    return builders(ctx.host.conversations(), practice(ctx.host))
  },
  /** Send to my stick: `commit`, the version she was shown as sendable, goes onto the stick now, through the same
   * checks as any update; refused when Play plays another version by now. */
  async send(args: { commit: string; stick?: string } | null, ctx: Ctx) {
    const stick = findStick(sticks, args?.stick ?? 'mine')
    return withWhy(stick ? await sendPlay(stick, realpathSync(ctx.host.projectRoot), args?.commit) : unknownStick)
  },
  /**
   * The newest StickPets release and what it brings (Grown-ups' Update): the staged bundle (`dad`, put in the Studio by
   * studio/sync), else the game's `upstream` remote, else the copy in the Studio's image. `studio: 'newer'` says the Studio's own
   * files changed too, which only rebuilding its image brings (studio/deploy).
   */
  async release(args: Source | null, ctx: Ctx) {
    if (updater.state.phase === 'running') throw new Error('An update is running')
    const { oid: _oid, ...found } = await release(realpathSync(ctx.host.projectRoot), { dad: args?.dad === true })
    return found
  },
  /**
   * Brings the release into the family’s game: merged and checked (`stickpets check`, every Studio extension loaded) on the
   * `stickpets-update` branch, and her `main` moves only when all of it passed. Returns at once; `updateStatus` follows it.
   * No caller names what to fetch: anyone on the home Wi-Fi may open the Studio (the owner's choice), and its uploads
   * land in the container too; `dad` takes only the bundle studio/sync put at a fixed path with `docker exec`.
   */
  async update(args: Source | null, ctx: Ctx) {
    const { host } = ctx
    const game = realpathSync(host.projectRoot)
    return startUpdate(updater, game, { dad: args?.dad === true }, () => broken(host).map((e) => `${e.name}: ${e.error.split('\n')[0]}`), () => {
      if (play.copy === game || !play.copy) start(host, game, play.pet)
    })
  },
  /** The update running, or how the last one ended: `green`, or `red` with what broke (`resolved` once the family’s game has it). */
  async updateStatus(_args: unknown, ctx: Ctx) {
    return updateStatus(updater, realpathSync(ctx.host.projectRoot))
  },
  /** My stick's legacy pair action. Additional sticks register on hello instead. */
  async pair() {
    pair(sticks.get('mine')!)
    keepSticks(sticks)
    const url = new URL(ORIGINS[0])
    url.port = String(Number(url.port || (url.protocol === 'https:' ? 443 : 80)) + 2)
    return { url: url.origin }
  },
}

const unknownStick = { sent: false, reason: 'unknownStick' } as const

// Keep the English reason for existing action callers; the screen reads the structured reason instead.
const withWhy = <T extends { reason?: SendReason }>(result: T) => ({ ...result, why: sendReason(strings.en, result.reason) })

function sendPlay(stick: Stick, game: string, commit: string | undefined) {
  if (play.phase !== 'playing' || !play.commit || commit !== play.commit) return { sent: false, reason: 'changed' } as const
  return sendTo(stick, game, play.copy, play.pet, commit)
}
