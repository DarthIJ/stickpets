/**
 * The door the stick calls (studio/STICK-LINK.md): port 4802 of the container, published like 4800 and 4801. The
 * stick says hello, sends its screen, downloads the version offered to it and says when it got it, with its MAC and
 * pet (or My stick's old token). Play and her agents read its last screen and state. Closed, connections and
 * all, before that core lets go, so the next one finds the port free.
 */
import { createHash, timingSafeEqual } from 'node:crypto'
import { createReadStream, readFileSync } from 'node:fs'
import { createServer, type IncomingMessage, type ServerResponse } from 'node:http'
import { got, hello, keepSticks, log, showScreen, STICK_MAC, type Stick } from './stick.ts'
import { PET_ID } from './pets.ts'

const PORT = 4802
const HELLO_LIMIT = 4 << 10 // a /state text is under 1 KB
const SCREEN_LIMIT = 256 << 10

export async function openDoor(sticks: Map<string, Stick>, add: (mac: string, pet: string) => Stick | undefined, opened: AsyncDisposableStack) {
  let closing = false
  const server = createServer((request, response) =>
    void answer(sticks, add, () => closing, request, response).catch((error) => {
      log(sticks.get('mine')!, `door: ${request.method}: ${error}`)
      if (response.headersSent) response.destroy()
      else reply(response, 500)
    }),
  )
  await new Promise<void>((resolve, reject) => {
    server.once('error', reject)
    server.listen(PORT, '0.0.0.0', resolve)
  })
  opened.defer(
    () =>
      new Promise<void>((resolve) => {
        closing = true
        for (const stick of sticks.values()) stick.generation++ // let no in-flight request change them now
        server.close(() => resolve())
        server.closeAllConnections() // a download cut short: the stick tries again at its next hello
      }),
  )
}

async function answer(
  sticks: Map<string, Stick>, add: (mac: string, pet: string) => Stick | undefined, closing: () => boolean,
  request: IncomingMessage, response: ServerResponse,
) {
  const { pathname, searchParams } = new URL(request.url ?? '/', 'http://door')
  const route = `${request.method} ${pathname}`
  // For the Studio's own page and agents: open, as the Studio itself is on the home network.
  if (route === 'GET /screen.bmp' || route === 'GET /state') {
    const stick = sticks.get(searchParams.get('stick') ?? 'mine')
    if (route === 'GET /screen.bmp') return stick?.screen ? reply(response, 200, stick.screen, 'image/bmp') : reply(response, 404)
    if (!stick?.hello) return reply(response, 404)
    return reply(response, 200, `seen ${Math.round((Date.now() - stick.hello.at) / 1000)}\n${stick.hello.text}`)
  }
  const mine = sticks.get('mine')!
  const paired = hasToken(mine, request)
  const header = request.headers['x-stick']
  const mac = typeof header === 'string' && STICK_MAC.test(header) ? header : undefined
  const pet = request.headers['x-stick-pet'] ?? (paired ? mine.pet : undefined)
  if ((!paired && !mac) || typeof pet !== 'string' || !PET_ID.test(pet)) return reply(response, 400)
  const id = paired ? 'mine' : mac!
  const known = sticks.get(id)
  const generation = known?.generation
  const stale = () => closing() || generation !== known?.generation
  if (route === 'POST /hello') {
    const text = await body(request, HELLO_LIMIT)
    if (!text) return reply(response, 413)
    if (stale()) return reply(response, 409)
    // Another hello might have registered this MAC while we read the body.
    const stick = sticks.get(id) ?? add(id, pet)
    if (!stick) return reply(response, 403) // no matching setup in the family’s game, or too many sticks
    const message = await hello(stick, text.toString('utf8'), pet, mac, stick.generation)
    if (!message) return reply(response, 409)
    keepSticks(sticks)
    return reply(response, 200, message)
  }
  const stick = known
  if (!stick || stick.pet !== pet) return reply(response, 404)
  if (route === 'PUT /screen') {
    const bmp = await body(request, SCREEN_LIMIT)
    if (!bmp) return reply(response, 413)
    if (bmp.subarray(0, 2).toString('latin1') !== 'BM') return reply(response, 400)
    if (stale()) return reply(response, 409)
    showScreen(stick, bmp)
    return reply(response, 204)
  }
  // The stick has every byte of the offer, checked: a try, once, and the offer ends.
  if (request.method === 'POST' && pathname.startsWith('/got/'))
    return reply(response, got(stick, pathname.slice(5)) ? 204 : 404)
  const image = stick.offer
  if (request.method === 'GET' && image && pathname === `/firmware/${image.sha256}`) {
    response.writeHead(200, { 'content-type': 'application/octet-stream', 'content-length': image.bytes })
    const file = createReadStream(image.path)
    file.on('error', () => response.destroy())
    return void file.pipe(response)
  }
  reply(response, 404)
}

/** Only My stick's legacy token is recognised; a wrong one doesn't stop MAC registration. */
function hasToken(mine: Stick, request: IncomingMessage) {
  const given = /^Bearer (\S+)$/.exec(request.headers.authorization ?? '')?.[1]
  if (!given) return false
  let token: string
  try {
    token = readFileSync(mine.paths.token, 'utf8').trim()
  } catch {
    return false
  }
  const hash = (text: string) => createHash('sha256').update(text).digest()
  return token !== '' && timingSafeEqual(hash(given), hash(token))
}

/** The request's body, or undefined once it is longer than `limit` (the answer then closes the connection). */
function body(request: IncomingMessage, limit: number) {
  return new Promise<Buffer | undefined>((resolve, reject) => {
    if (Number(request.headers['content-length']) > limit) return resolve(undefined)
    const chunks: Buffer[] = []
    let size = 0
    request.on('data', (chunk: Buffer) => {
      size += chunk.length
      if (size > limit) resolve(undefined)
      else chunks.push(chunk)
    })
    request.on('end', () => resolve(Buffer.concat(chunks)))
    request.on('error', reject)
  })
}

function reply(response: ServerResponse, status: number, content?: string | Buffer, type = 'text/plain') {
  const close = status === 413 ? { connection: 'close' } : {}
  // Always sized, never chunked: the stick's HTTP client (and the simulator's) reads an answer by its length.
  const sized = { 'content-length': content === undefined ? 0 : Buffer.byteLength(content) }
  response.writeHead(status, content === undefined ? { ...sized, ...close } : { 'content-type': type, ...sized, ...close })
  response.end(content)
}
