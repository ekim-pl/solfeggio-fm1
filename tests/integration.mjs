import { strict as assert } from 'node:assert'
import { execFileSync } from 'node:child_process'
import { writeFileSync, readFileSync } from 'node:fs'
import { setFrame, getFrame, readState } from '../../solfeggio-studio/dist/link.js'
import { initialStudio } from '../../solfeggio-studio/dist/presets.js'

const dir = 'app/build/host'
const scene = {
  ...initialStudio,
  solo: false,
  selected: [174, 963],
  levels: { 174: 0, 963: 47 },
  seconds: 300,
  overrides: { 963: { enabled: true, seed: 9999, depth: 100, stepMs: 500 } },
}
const send = (data) => 'sysex ' + Buffer.from(data).toString('hex').match(/../g).join(' ')
const bad = setFrame(initialStudio, 6)
bad[14] ^= 1
writeFileSync(
  dir + '/exchange.txt',
  `wait 500
sysex_log out:frames.bin
tap PLAY
${send(setFrame(scene, 1))}
${send(getFrame(2))}
expect mask 16
tap GLO
${send(setFrame(scene, 3))}
expect mask 257
${send(bad)}
${send(getFrame(4))}
expect mask 257
tap GLO
${send(setFrame(initialStudio, 7))}
${send(getFrame(8))}
wait 200
expect mask 257
expect playing 1
expect store_writes 0
expect link 0
sysex_log off
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/exchange.txt', dir], { stdio: 'inherit' })
const frames = readFileSync(dir + '/frames.bin')
assert.equal(frames.length, 132)
for (const id of [3, 4]) {
  const offset = (id - 3) * 66
  const received = readState(frames.subarray(offset, offset + 66), id, initialStudio)
  assert.ok(received)
  assert.deepEqual(setFrame(received, id), setFrame(scene, id))
}
console.log('Studio → SOL-1 host → Studio passed. No traffic with Link off.')

import { drift } from '../../solfeggio-studio/dist/mix.js'
const probes = readFileSync(dir + '/phase.txt', 'utf8')
  .trim()
  .split('\n')
const references = new Map()
let maxError = 0
for (const row of probes) {
  const [rate, seconds, stepMs, i, phase] = row.split(' ').map(Number)
  if (!references.has(stepMs))
    references.set(stepMs, drift({ seed: 9999, depth: 100, stepMs }, 528, seconds))
  const cycles = (528 * (i % rate)) / rate + references.get(stepMs)(i / rate)
  const diff = phase - cycles
  maxError = Math.max(maxError, Math.abs(diff - Math.round(diff)))
}
console.log('Maximum observed phase error (cycles):', maxError, 'across', probes.length, 'checks')
assert.ok(probes.length > 10000 && maxError < 0.001)

// Damage the first copy of the saved settings in a simulator image only.
const flash = readFileSync(dir + '/saved.bin')
assert.equal(flash[0xfc100], 0x7d)
flash[0xfc100] ^= 1
writeFileSync(dir + '/damaged.bin', flash)
writeFileSync(
  dir + '/recovery.txt',
  `flash_load out:damaged.bin
reboot
wait 600
expect mask 16
expect level 100
expect link 0
expect playing 0
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/recovery.txt', dir], { stdio: 'inherit' })
