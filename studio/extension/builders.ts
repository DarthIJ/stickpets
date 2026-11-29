/**
 * Her builders: each job Bun-Bun hands off is its own forest animal, so she can tell them apart. A job gets its animal
 * the first time anyone asks (the Studio's status, or the `builder_name` tool), and keeps it in ~/bunny/builders.json:
 * the first animal no job in sight uses, once all are taken the one used least. Jobs from before the animals stay
 * Builder Fox. A job marked "hidden" there has none, so the Studio doesn't show it.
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

const FILE = join(homedir(), 'bunny', 'builders.json')
const DAY = 24 * 60 * 60_000

/** Bun-Bun's jobs: its branches (label `coordinator`), and any job it ran as its own subagent. */
const jobsOf = (conversations: Summary[]) => {
  const bunbun = conversations.find((c) => c.label === 'agent' && c.title === '@ultimate') // not hidden test agents
  return conversations.filter((c) => c.label === 'coordinator' || (!!bunbun && c.parentConversationId === bunbun.id))
}
/** In sight: working, or busy within two days (what Friends lists). */
const inSight = (c: Summary, now: number) => c.busy || now - (c.inputAt ?? c.answerAt ?? 0) < 2 * DAY

/** Every job's animal, giving one to each job without; written before it is returned. */
export function builders(conversations: Summary[], now = Date.now()): Record<number, Builder> {
  const jobs = jobsOf(conversations).toSorted((a, b) => a.id - b.id)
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
  const animal = (key: string) => ANIMALS.find((a) => a.key === key) ?? ANIMALS[0]
  return Object.fromEntries(jobs.filter((job) => kept[job.id] !== 'hidden').map((job) => [job.id, animal(kept[job.id])]))
}
