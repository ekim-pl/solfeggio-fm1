// SPDX-License-Identifier: MPL-2.0
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { studioModule } from './studio.mjs'
const { inspectProject, projectBackup } = await studioModule('project')
const image = readFileSync('app/build/host/project.bin')
const first = projectBackup(image, 1)
assert.equal(first.generation, 2)
assert.equal(first.mode, 'LIVE')
assert.equal(first.events, 8)
assert.equal(projectBackup(image, 2).generation, 1)
assert.equal(inspectProject(first.data).generation, 2)
first.data[300] ^= 1
assert.equal(inspectProject(first.data), null)
for (let block = 0; block < 4; block++) {
  const damaged = Buffer.from(image)
  damaged[0xa4000 + (4 + block) * 8192 + 256] ^= 1
  assert.equal(projectBackup(damaged, 1).generation, 1)
}
assert.equal(projectBackup(image.subarray(0, 900000), 1), null)
console.log('Studio recovered both projects and rejected torn generations')
const composer = projectBackup(readFileSync('app/build/host/composer.bin'), 1)
assert.equal(composer.mode, 'COMPOSER')
const masks = new DataView(composer.data.buffer, composer.data.byteOffset)
assert.equal(masks.getUint32(44, true), (1 << 9) | (1 << 15))
assert.equal(composer.data[48], 20)
assert.equal(composer.data[2992], 1)
assert.equal(composer.data[3440], 16)
console.log('Studio recovered Composer masks, tuning and beat from FM-1 storage')
