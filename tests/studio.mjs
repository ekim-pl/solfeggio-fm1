// SPDX-License-Identifier: MPL-2.0
import { statSync } from 'node:fs'
import { resolve } from 'node:path'
import { fileURLToPath, pathToFileURL } from 'node:url'

const defaultStudio = fileURLToPath(new URL('../../solfeggio-studio/', import.meta.url))

export function studioModule(name) {
  const override = process.env.SOL_STUDIO_DIR
  if (override === '') throw new Error('SOL_STUDIO_DIR must name a Studio checkout')
  const file = resolve(override ?? defaultStudio, 'dist', name + '.js')
  if (!statSync(file, { throwIfNoEntry: false })?.isFile()) {
    throw new Error(`Missing Studio module: ${file}. Run npm test in Studio and check SOL_STUDIO_DIR.`)
  }
  return import(pathToFileURL(file).href)
}
