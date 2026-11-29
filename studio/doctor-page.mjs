// studio/doctor's look at the Studio's page in Chrome: Friends, Chat and Play with no title bar and no failed
// extension, the simulator's screen playing, Bun-Bun answering one message, and Grown-ups behind its 3 s hold with
// the model connection and what that message cost.
// With --lan, the page as an iPad on the home network sees it (plain HTTP, not this computer: studio.lan is mapped
// here), where the browser leaves out what only secure pages get: no failed extension, a photo attaches, and Grown-ups
// sends the parent to the Studio's computer to connect an account.
//   node studio/doctor-page.mjs [--lan] <studio url> <ultimate clone> [provider]
const lan = process.argv[2] === '--lan'
const [url, ultimate, provider] = process.argv.slice(lan ? 3 : 2)
const { chromium } = await import(`${ultimate}/node_modules/playwright-core/index.mjs`)

const browser = await chromium.launch({
  channel: 'chrome',
  args: lan ? ['--host-resolver-rules=MAP studio.lan 127.0.0.1'] : [],
})
const fail = async (why, page) => {
  if (page) await page.screenshot({ path: '/tmp/stickpets-doctor.png' }).catch(() => {})
  console.error(`doctor: ${why}${page ? ' (page: /tmp/stickpets-doctor.png)' : ''}`)
  await browser.close()
  process.exit(1)
}
try {
  const page = await browser.newPage({ viewport: { width: 1180, height: 820 } })
  await page.goto(url, { timeout: 30_000 })
  await page.getByRole('button', { name: /^Show Bun-Bun’s chat/ }).waitFor({ timeout: 60_000 })
  if (lan) {
    if (await page.evaluate(() => isSecureContext)) await fail('studio.lan counts as a secure page, so it proves nothing', page)
    await page.waitForTimeout(3000) // extensions that fail as they load show their card meanwhile
    const failed = await page.getByText(/extension \S+ failed/i).allTextContents()
    if (failed.length) await fail(`over the home network an extension failed: ${failed.join('; ')}`, page)
    const png = Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg==', 'base64')
    const errors = []
    page.on('pageerror', (error) => errors.push(error.message))
    await page.locator('[data-ui="composer"] input[type="file"]').first().setInputFiles({ name: 'drawing.png', mimeType: 'image/png', buffer: png }, { timeout: 10_000 })
    await page.locator('[data-ui="composer"] img').first().waitFor({ timeout: 15_000 }).catch(() => fail(`a photo did not attach${errors.length ? `: ${errors.join('; ')}` : ''}`, page))
    console.log('doctor: over the home network: no failed extension, a photo attaches')

    // A typed key must not cross the Wi-Fi: upstream's login dialog, opened as from the palette, never shows its
    // providers or a secret field (watched every frame), and the Studio's note sends the parent to its computer.
    await page.evaluate(() => {
      window.loginSeen = false
      const seen = (selector) => [...document.querySelectorAll(selector)].some((each) => each.getClientRects().length)
      const watch = () => {
        if (seen('input[placeholder^="Search providers"], input[type="password"]')) window.loginSeen = true
        requestAnimationFrame(watch)
      }
      requestAnimationFrame(watch)
    })
    await page.keyboard.press('ControlOrMeta+k')
    await page.keyboard.type('Log in to a provider')
    await page.getByRole('option', { name: /Log in to a provider/ }).first().click({ timeout: 5000 })
      .catch(() => fail('the palette has no "Log in to a provider"', page))
    const note = page.getByRole('dialog', { name: 'Connect on the Studio’s computer' })
    await note.waitFor({ timeout: 5000 }).catch(() => fail('over the home network, Log in does not say to connect on the Studio’s computer', page))
    const here = `http://localhost:${new URL(url).port}`
    if (!(await note.textContent()).includes(here)) await fail(`the note does not name ${here}`, page)
    await note.getByRole('button', { name: 'OK' }).click({ timeout: 5000 })
    await page.getByRole('dialog').waitFor({ state: 'detached', timeout: 5000 })
      .catch(() => fail('a dialog stays open after OK', page))
    if (await page.evaluate(() => window.loginSeen)) await fail('over the home network the login dialog showed its providers or a secret field', page)
    // Grown-ups too: the note in place of Connect an account.
    const gate = page.getByRole('button', { name: 'Grown-ups', exact: true })
    const box = await gate.boundingBox()
    await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2)
    await page.mouse.down()
    await page.waitForTimeout(3300)
    await page.mouse.up()
    await page.getByText('To keep the key off the Wi-Fi').waitFor({ timeout: 5000 })
      .catch(() => fail('over the home network Grown-ups does not say to connect on the Studio’s computer', page))
    if (await page.getByRole('button', { name: 'Connect an account' }).isVisible()) await fail('over the home network Grown-ups offers Connect an account', page)
    console.log('doctor: over the home network: Log in and Grown-ups send the parent to the Studio’s computer')
    await browser.close()
    process.exit(0)
  }
  for (const heading of ['Friends', 'Play'])
    if (!(await page.getByRole('heading', { name: heading }).isVisible())) await fail(`no ${heading} on the page`, page)
  if (await page.locator('[data-ui="titlebar"]').isVisible()) await fail("Ultimate's title bar shows", page)
  const failed = await page.getByText(/extension \S+ failed/i).allTextContents()
  if (failed.length) await fail(`an extension failed: ${failed.join('; ')}`, page)
  console.log('doctor: the page shows Friends, Chat and Play, no title bar, no failed extension')

  // The simulator builds on the Studio's first start: its screen plays once that is done.
  await page
    .waitForFunction(() => document.querySelector('img[alt="The starter game"]')?.naturalWidth > 0, null, { timeout: 300_000 })
    .catch(() => fail('the simulator never played in Play', page))
  console.log('doctor: Play shows the simulator')

  if (provider) {
    // Bun-Bun's conversation, from its Friends button ("Show Bun-Bun's chat (#1)"), and the text of its newest answer.
    const label = await page.getByRole('button', { name: /^Show Bun-Bun’s chat/ }).getAttribute('aria-label')
    const id = Number(/#(\d+)/.exec(label)?.[1])
    const answer = () =>
      page.evaluate(async (id) => {
        const signal = AbortSignal.timeout(10_000)
        const response = await fetch(`/api/conversations/${id}/history?before=${2 ** 31}`, { signal })
        const { entries } = await response.json() // the body under the same deadline
        const text = (entry) =>
          (entry.model ?? [])
            .flatMap((message) => (Array.isArray(message.content) ? message.content : []))
            .filter((part) => part.type === 'text')
            .map((part) => part.text)
            .join('')
        // A whole answer: a stream that broke after some text keeps it, with stopReason "error".
        const done = (entry) => entry.model?.some((message) => message.role === 'assistant' && message.stopReason === 'stop')
        const last = entries.find((entry) => entry.kind === 'pi.assistant' && done(entry) && text(entry).trim())
        return last ? { id: last.id, text: text(last).trim() } : { id: 0, text: '' }
      }, id)
    const before = (await answer()).id
    const composer = page.locator('[data-ui="composer"] textarea').first()
    await composer.fill('Say hello in three words.', { timeout: 10_000 })
    await composer.press('Enter', { timeout: 10_000 })
    let reply = { id: 0, text: '' }
    for (const deadline = Date.now() + 120_000; Date.now() < deadline; await page.waitForTimeout(2000)) {
      reply = await answer()
      if (reply.id > before) break
    }
    if (reply.id <= before) await fail('Bun-Bun did not answer within 2 minutes', page)
    console.log(`doctor: Bun-Bun answered: "${reply.text.slice(0, 80)}"`)

  }

  // Grown-ups: a click only says to hold it; held 3 s with the mouse, it opens on the proxy and a spend above $0.
  const gate = page.getByRole('button', { name: 'Grown-ups', exact: true })
  const back = page.getByRole('button', { name: 'Back to the Studio' })
  await gate.click({ timeout: 10_000 })
  await page.getByText('Hold for 3 seconds').waitFor({ timeout: 5000 })
  if (await back.isVisible()) await fail('a click on Grown-ups opened it', page)
  const box = await gate.boundingBox()
  await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2)
  await page.mouse.down()
  await page.waitForTimeout(3300)
  await page.mouse.up()
  await back.waitFor({ timeout: 5000 }).catch(() => fail('holding Grown-ups for 3 s did not open it', page))
  if (provider) await page
    .locator('.grownups-provider', { hasText: provider })
    .waitFor({ timeout: 10_000 })
    .catch(() => fail('Grown-ups does not show the supplied model provider connected', page))
  // On the Studio's own computer (the doctor opens localhost) a key may be typed in: it stays on loopback.
  await page
    .getByRole('button', { name: 'Connect an account' })
    .waitFor({ timeout: 5000 })
    .catch(() => fail('Grown-ups on localhost does not offer Connect an account', page))
  // The total so far (its last figure), which the page asks for again every 30 s.
  const spent = provider && await page
    .waitForFunction(() => {
      const total = [...document.querySelectorAll('.grownups-figure')].at(-1)?.textContent ?? ''
      return /^(< )?\$\d/.test(total) && total !== '$0.00' && total
    }, null, { timeout: 45_000 })
    .then((handle) => handle.jsonValue(), () => fail('Grown-ups shows no spending above $0 after a message', page))
  await back.click({ timeout: 5000 })
  await gate.waitFor({ timeout: 5000 })
  console.log(provider
    ? `doctor: Grown-ups opens after a 3 s hold, shows the model provider connected and ${spent} spent`
    : 'doctor: Grown-ups opens after a 3 s hold and offers Connect an account (no model provider supplied)')
} catch (error) {
  await fail(String(error).split('\n')[0])
}
await browser.close()
