/**
 * What the Studio's model calls cost, by day, for Grown-ups. Pi keeps each conversation's running total
 * (`pi.usage`) but not when it grew, so the Studio watches those totals change and adds each rise to the day it happens
 * on: one scan when the harness opens, then only the commits that change a total (as upstream's status line does).
 *
 * The ledger (`~/.studio/spend.json`) keeps the last 30 days and since when it has counted. It is
 * saved a second after each rise, so a hard stop loses at most that second's day; a rise the Studio did not see happen
 * (the total grew while it was not counting) is in the total but on no day.
 */
import { existsSync, mkdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs'
import { homedir } from 'node:os'
import { dirname, join } from 'node:path'
import { BACKGROUND_CONTEXT } from '@earendil-works/chord/context'
import { UsageDoc } from '@earendil-works/pi-durable'
import type { Cursor } from '@earendil-works/pi-durable'

type Bucket = { cost?: { total?: number } }
type Usage = { models?: Record<string, Bucket>; tools?: Record<string, Bucket> } | null | undefined
type Change = { type: string; conversationId?: number; kind?: string; value?: unknown; record: { kind: string } }
export type SpendHarness = {
  commit<T>(
    body: (tx: {
      scanConversations(query: object, limit: number, cursor?: Cursor): Promise<{ items: { id: number }[]; next?: Cursor }>
      doc(token: typeof UsageDoc, id: number): Promise<Usage>
    }) => Promise<T>,
    context: typeof BACKGROUND_CONTEXT,
  ): Promise<T>
  observeCommits(observer: { advance(publication: { changes: Change[] }): void; end(): void }): { detach(): void }
}
type Ledger = { since: string; days: Record<string, number> }

const FILE = join(homedir(), '.studio', 'spend.json')
const KEEP = 30
/** The local calendar date `ago` days back, as YYYY-MM-DD (by calendar, so a daylight-saving day is still one day). */
function day(ago = 0) {
  const date = new Date()
  date.setDate(date.getDate() - ago)
  return date.toLocaleDateString('sv')
}

const costOf = (usage: Usage) =>
  [...Object.values(usage?.models ?? {}), ...Object.values(usage?.tools ?? {})].reduce(
    (sum, bucket) => sum + (Number.isFinite(bucket.cost?.total) ? bucket.cost!.total! : 0),
    0,
  )

/** The saved ledger, or none when there is none or it is not one (then counting starts again, from now). */
function read(): Ledger | undefined {
  try {
    const ledger = JSON.parse(readFileSync(FILE, 'utf8')) as Ledger
    const amount = (value: unknown) => typeof value === 'number' && Number.isFinite(value) && value >= 0
    const date = (value: unknown) => typeof value === 'string' && /^\d{4}-\d{2}-\d{2}$/.test(value)
    const plain = (value: unknown) => !!value && Object.getPrototypeOf(value) === Object.prototype // not an array
    if (plain(ledger) && date(ledger.since) && plain(ledger.days)
      && Object.entries(ledger.days).every(([key, value]) => date(key) && amount(value)))
      return ledger
  } catch {}
  return undefined
}

/** Written whole to a new file, then put in place: a write that stops halfway leaves the previous ledger. */
function write(ledger: Ledger) {
  for (const key of Object.keys(ledger.days)) if (key <= day(KEEP)) delete ledger.days[key]
  mkdirSync(dirname(FILE), { recursive: true })
  writeFileSync(`${FILE}.new`, JSON.stringify(ledger))
  renameSync(`${FILE}.new`, FILE)
}

export function newSpend() {
  return { ledger: undefined as Ledger | undefined, totals: new Map<number, number>(), total: 0, unsaved: undefined as string | undefined }
}
export type Spend = ReturnType<typeof newSpend>

/** Count from now on, until `opened` ends. */
export async function watchSpend(spend: Spend, harness: SpendHarness, opened: AsyncDisposableStack) {
  // Saved soon after each rise and when the open ends; a save that fails (a full disk) keeps the ledger in memory,
  // says why in `unsaved`, and is tried again with the next rise.
  let pending: ReturnType<typeof setTimeout> | undefined
  const save = () => {
    pending = undefined
    if (!spend.ledger) return
    try {
      write(spend.ledger)
      spend.unsaved = undefined
    } catch (error) {
      if (!spend.unsaved) console.error(`studio: could not save spending: ${String(error)}`)
      spend.unsaved = String(error)
    }
  }
  const add = (id: number, cost: number) => {
    const rise = cost - (spend.totals.get(id) ?? 0)
    spend.totals.set(id, cost)
    spend.total += rise
    if (rise > 0 && spend.ledger) {
      spend.ledger.days[day()] = (spend.ledger.days[day()] ?? 0) + rise
      pending ??= setTimeout(save, 1000)
    }
  }
  // The scan and the subscription in one commit, so no change falls between them.
  await harness.commit(async (tx) => {
    spend.ledger = undefined // the scan only counts what is there; the ledger says what is new
    spend.totals.clear()
    spend.total = 0
    let cursor: Cursor | undefined
    do {
      const page = await tx.scanConversations({}, 256, cursor)
      for (const { id } of page.items) add(id, costOf(await tx.doc(UsageDoc, id)))
      cursor = page.next
    } while (cursor !== undefined)
    spend.ledger = read() ?? { since: day(), days: {} }
    const observation = harness.observeCommits({
      advance: (publication) => {
        for (const change of publication.changes)
          if (change.type === 'document' && change.conversationId !== undefined && change.record.kind === UsageDoc.definition.kind)
            add(change.conversationId, change.kind === 'change' ? costOf(change.value as Usage) : 0)
      },
      end: () => {},
    })
    opened.defer(() => observation.detach())
  }, BACKGROUND_CONTEXT)
  save()
  opened.defer(() => {
    clearTimeout(pending)
    save()
  })
}

/** Today, the last 7 days (today included), everything Pi has priced, and since when the days are counted. */
export function spendNow(spend: Spend) {
  const days = spend.ledger?.days ?? {}
  const sum = (from: number) => Object.entries(days).filter(([key]) => key > day(from)).reduce((s, [, v]) => s + v, 0)
  return { today: days[day()] ?? 0, week: sum(7), total: spend.total, counting: spend.ledger?.since, unsaved: spend.unsaved }
}
