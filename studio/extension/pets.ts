import { readFileSync, readdirSync } from 'node:fs'
import { join } from 'node:path'

export const PET_ID = /^[a-z0-9][a-z0-9_-]*$/

function json(file: string) {
  try { return JSON.parse(readFileSync(file, 'utf8')) } catch { return undefined }
}

/** Setups name the pet they build. A family file shadows a public one of the same name. */
export function setupOf(project: string, pet: string): string | undefined {
  if (!PET_ID.test(pet)) return undefined
  const seen = new Set<string>()
  for (const dir of ['family/sticks', 'sticks']) {
    const folder = join(project, dir)
    let files: string[]
    try { files = readdirSync(folder).filter((name) => name.endsWith('.json')).sort() } catch { continue }
    const exact = files.indexOf(`${pet}.json`)
    if (exact !== -1) files.unshift(files.splice(exact, 1)[0])
    for (const file of files) {
      if (seen.has(file)) continue
      seen.add(file)
      if (json(join(folder, file))?.pet === pet) return file.slice(0, -5)
    }
  }
}

export function petWord(project: string, pet: string): string {
  if (!PET_ID.test(pet)) return pet
  const family = json(join(project, 'family/extensions', pet, 'extension.json'))
  const manifest = family ?? json(join(project, 'extensions', pet, 'extension.json'))
  return typeof manifest?.animal === 'string' && manifest.animal ? manifest.animal : pet
}
