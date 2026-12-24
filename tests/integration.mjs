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
assert.equal(flash[0xfc108], 0x7d)
flash[0xfc108] ^= 1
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

// Construct A/B sectors in the simulator's flash format, including its CRCs.
function crc32(data) {
  let value = -1
  for (const byte of data) {
    value ^= byte
    for (let k = 0; k < 8; k++) value = (value >>> 1) ^ (value & 1 ? 0xedb88320 : 0)
  }
  return ~value >>> 0
}
const original = readFileSync(dir + '/saved.bin')
const bank = original.subarray(0xfc100, 0xfc100 + 2696)
assert.equal(bank.subarray(0, 4).toString(), 'SLB\x02')
function sector(image, offset, seq, payload) {
  const block = image.subarray(offset, offset + 4096)
  block.fill(0xff)
  block.writeUInt32LE(0x30583058, 0)
  block.writeUInt32LE(0, 4)
  block.writeUInt32LE(seq, 8)
  block.writeUInt32LE(payload.length, 12)
  block.writeUInt32LE(crc32(payload), 16)
  block.writeUInt32LE(crc32(block.subarray(0, 28)), 28)
  payload.copy(block, 256)
}
function boot(image, expectations) {
  writeFileSync(dir + '/test-store.bin', image)
  writeFileSync(
    dir + '/boot.txt',
    'flash_load out:test-store.bin\nreboot\nwait 600\nexpect playing 0\nexpect link 0\n' +
      expectations +
      '\n',
  )
  execFileSync(dir + '/sol-1_host', [dir + '/boot.txt', dir], { stdio: 'inherit' })
}
const legacy = Buffer.from(original)
sector(legacy, 0xfc000, 1, bank.subarray(8, 72))
boot(
  legacy,
  'expect mask 17\nexpect user_count 1\nturn PRESET 1\ntap SAVE\nreboot\nwait 600\nexpect user_count 2',
)
const pair = Buffer.from(original)
const replacement = Buffer.from(bank)
frames.copy(replacement, 8, 1, 65)
sector(pair, 0xfd000, 2, replacement)
boot(pair, 'expect mask 257')
pair[0xfd108] ^= 1
boot(pair, 'expect mask 17')
pair.fill(255, 0xfd000, 0xfd100)
boot(pair, 'expect mask 17')
const unknown = Buffer.from(original)
sector(unknown, 0xfc000, 2, Buffer.from('SLB3'))
boot(unknown, 'expect mask 16\ntap SAVE\nexpect store_writes 0')
sector(unknown, 0xfc000, 3, Buffer.concat([bank, Buffer.of(1)]))
boot(unknown, 'tap SAVE\ntap SAVE\nexpect store_writes 0')

import { flat } from '../../solfeggio-studio/dist/effects.js'
const v2 = { ...scene, fx: { ...flat(), reverb: 47, noise: 10, session: 5 } }
const stale = setFrame({ ...v2, fx: flat() }, 5, 1)
writeFileSync(
  dir + '/versioned.txt',
  `wait 500
tap GLO
sysex_log out:extended.bin
${send(getFrame(1, 2))}
${send(setFrame(v2, 2, 1))}
expect reverb 47
expect noise 10
expect session 5
turn K1 -1
wait 40
${send(stale)}
expect reverb 47
expect level 69
expect store_writes 0
${send(getFrame(6, 2))}
sysex_log off
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/versioned.txt', dir], { stdio: 'inherit' })
const ext = readFileSync(dir + '/extended.bin')
assert.equal(ext.length, 4 * 88)
assert.equal(ext[84], 1)
assert.equal(ext[88 + 84], 2)
assert.equal(ext[176 + 7], 4)
assert.equal(ext[264 + 84], 3)
assert.deepEqual(readState(ext.subarray(88, 176), 2, initialStudio).fx, v2.fx)
