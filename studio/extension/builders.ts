/**
 * Her builders: each job Bun-Bun hands off is its own forest animal, so she can tell them apart. A job gets its animal
 * the first time anyone asks (the Studio's status, or the `builder_name` tool), and keeps it in ~/bunny/builders.json:
 * the first animal no job in sight uses, once all are taken the one used least. Jobs from before the animals stay
 * Builder Fox. A job marked "hidden" there has none, so the Studio doesn't show it. This file is the one place that
 * knows Bun-Bun, its jobs, which of them Friends lists, and each job's step for Friends and Practice.
 */
import { existsSync, mkdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs'
import { homedir } from 'node:os'
import { join } from 'node:path'

export const ANIMALS = [
  { key: 'fox', name: 'Builder Fox', emoji: '🦊' },
  { key: 'badger', name: 'Builder Badger', emoji: '🦡' },
  { key: 'mouse', name: 'Builder Mouse', emoji: '🐭' },
  { key: 'hedgehog', name: 'Builder Hedgehog', emoji: '🦔' },
  { key: 'owl', name: 'Builder Owl', emoji: '🦉' },
  { key: 'squirrel', name: 'Builder Squirrel', emoji: '🐿️' },
  { key: 'deer', name: 'Builder Deer', emoji: '🦌' },
  { key: 'beaver', name: 'Builder Beaver', emoji: '🦫' },
  { key: 'raccoon', name: 'Builder Raccoon', emoji: '🦝' },
  { key: 'frog', name: 'Builder Frog', emoji: '🐸' },
] as const
export type Builder = (typeof ANIMALS)[number]

type Summary = { id: number; label?: string; title?: string; parentConversationId?: number; busy: boolean; inputAt?: number; answerAt?: number }
/** What Practice plays and how far it got, and the builder versions she can pick from its shelf. */
export type Practice = { helper?: number; phase: 'off' | 'building' | 'playing' | 'broken'; shelf: number[] }
/**
 * Where a builder is with her wish: `working` on it (since its latest input), `trying` (its version is going into
 * Practice), `ready` (its version plays in Practice), or `waiting` (its version is on the shelf for her). None otherwise.
 */
export type Step = 'working' | 'trying' | 'ready' | 'waiting'
export type Job = Pick<Builder, 'name' | 'emoji'> & { step?: Step; since?: number }
/**
 * Bun-Bun, its jobs by conversation, the jobs Friends lists (working, then waiting for her, then the latest), and
 * those whose version is on Practice's shelf for her to pick (by id).
 */
export type Builders = { bunbun?: number; jobs: Record<number, Job>; friends: number[]; shelf: number[] }

const FILE = join(homedir(), 'bunny', 'builders.json')
const DAY = 24 * 60 * 60_000

/** Bun-Bun's own conversation, @ultimate, never a hidden test agent. */
export const bunbunOf = (conversations: Summary[]) => conversations.find((c) => c.label === 'agent' && c.title === '@ultimate')
/** Bun-Bun's jobs: its branches (label `coordinator`), and any job it ran as its own subagent. */
const jobsOf = (conversations: Summary[], bunbun = bunbunOf(conversations)) =>
  conversations.filter((c) => c.label === 'coordinator' || (!!bunbun && c.parentConversationId === bunbun.id))
/** In sight: working, or busy within two days (what Friends lists). */
const inSight = (c: Summary, now: number) => c.busy || now - (c.inputAt ?? c.answerAt ?? 0) < 2 * DAY

function stepOf(job: Summary, practice: Practice): Pick<Job, 'step' | 'since'> {
  const ours = practice.helper === job.id
  if (ours && practice.phase === 'building') return { step: 'trying' }
  if (job.busy) return { step: 'working', since: job.inputAt }
  if (ours && practice.phase === 'playing') return { step: 'ready' }
  if (practice.shelf.includes(job.id)) return { step: 'waiting' }
  return {}
}

/** Every job's animal and step, giving an animal to each job without one (written before it is returned). */
export function builders(conversations: Summary[], practice: Practice, now = Date.now()): Builders {
  const bunbun = bunbunOf(conversations)
  const jobs = jobsOf(conversations, bunbun).toSorted((a, b) => a.id - b.id)
  const first = !existsSync(FILE)
  const kept: Record<string, string> = first ? {} : JSON.parse(readFileSync(FILE, 'utf8'))
  let changed = false
  for (const job of jobs) {
    if (kept[job.id]) continue
    // The first time: jobs already finished stay Builder Fox, as she knew them.
    if (first && !job.busy) {
      kept[job.id] = 'fox'
    } else {
      const used = new Map<string, number>(ANIMALS.map((animal) => [animal.key, 0]))
      for (const other of jobs)
        if (other.id !== job.id && kept[other.id] && kept[other.id] !== 'hidden' && inSight(other, now))
          used.set(kept[other.id], (used.get(kept[other.id]) ?? 0) + 1)
      const least = Math.min(...used.values())
      kept[job.id] = ANIMALS.find((animal) => used.get(animal.key) === least)!.key
    }
    changed = true
  }
  if (changed || first) {
    mkdirSync(join(homedir(), 'bunny'), { recursive: true })
    writeFileSync(`${FILE}.new`, JSON.stringify(kept))
    renameSync(`${FILE}.new`, FILE)
  }
  const animal = (key: string) => {
    const { name, emoji } = ANIMALS.find((a) => a.key === key) ?? ANIMALS[0]
    return { name, emoji }
  }
  const shown = jobs.filter((job) => kept[job.id] !== 'hidden')
  const shelved = (job: Summary) => practice.shelf.includes(job.id)
  // Working first, then versions waiting for her (all, however old: she answers them in that builder's chat), then the
  // latest of the rest, up to 8 in all.
  const friends = shown
    .filter((job) => inSight(job, now) || shelved(job))
    .toSorted((a, b) => Number(b.busy) - Number(a.busy) || Number(shelved(b)) - Number(shelved(a)) ||
      (b.inputAt ?? 0) - (a.inputAt ?? 0))
    .filter((job, index) => job.busy || shelved(job) || index < 8)
  return {
    bunbun: bunbun?.id,
    jobs: Object.fromEntries(shown.map((job) => [job.id, { ...animal(kept[job.id]), ...stepOf(job, practice) }])),
    friends: friends.map((job) => job.id),
    shelf: shown.filter(shelved).map((job) => job.id),
  }
}
