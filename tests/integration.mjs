import { strict as assert } from 'node:assert'
import { execFileSync } from 'node:child_process'
import { writeFileSync, readFileSync } from 'node:fs'
import { studioModule } from './studio.mjs'

const {
  frame,
  parseDiagnostics,
  parseSessionReport,
  setFrame,
  getFrame,
  readState,
} = await studioModule('link')
const { initialStudio } = await studioModule('presets')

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

const { drift } = await studioModule('mix')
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
assert.equal(flash[0xc8108], 0x7d)
flash[0xc8108] ^= 1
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
const bank = original.subarray(0xc8100, 0xc8100 + 2696)
assert.equal(bank.subarray(0, 4).toString(), 'SLB\x02')
function sector(image, offset, seq, payload, obj = 0) {
  const block = image.subarray(offset, offset + 4096)
  block.fill(0xff)
  block.writeUInt32LE(0x30583058, 0)
  block.writeUInt32LE(obj, 4)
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
// A unit coming from another firmware can already hold objects at
// the previous prototype addresses. Neither SAVE path may touch them.
const occupied = Buffer.alloc(1048576, 255)
sector(occupied, 0xfc000, 1, Buffer.from('foreign settings'))
occupied.fill(0x5a, 0xdc000, 0xe0000)
boot(occupied, `expect user_count 0
expect prefs_locked 0
expect screen 0
flash_dump out:mvp-before.bin
tap SAVE
tap EDIT
turn K1 -1
turn K3 1
wait 60
tap SAVE
expect store_writes 2
flash_dump out:mvp-store.bin
reboot
wait 600
expect restore 0
expect screen 0
expect user_count 1`)
// The simulator serializes only its mapped windows and objects. Compare
// like-for-like snapshots, including the old DC000..DFFFF data window.
const before = readFileSync(dir + '/mvp-before.bin')
assert.deepEqual(before.subarray(0xdc000, 0xe0000), occupied.subarray(0xdc000, 0xe0000))
const updated = readFileSync(dir + '/mvp-store.bin')
assert.deepEqual(updated.subarray(0, 0xc8000), before.subarray(0, 0xc8000))
assert.deepEqual(updated.subarray(0xca000, 0xcc000), before.subarray(0xca000, 0xcc000))
assert.deepEqual(updated.subarray(0xce000), before.subarray(0xce000))
const legacy = Buffer.from(original)
sector(legacy, 0xc8000, 1, bank.subarray(8, 72))
boot(
  legacy,
  'expect mask 17\nexpect user_count 1\nturn PRESET 1\ntap SAVE\nreboot\nwait 600\nexpect user_count 2',
)
const pair = Buffer.from(original)
const replacement = Buffer.from(bank)
frames.copy(replacement, 8, 1, 65)
sector(pair, 0xc9000, 2, replacement)
boot(pair, 'expect mask 257')
pair[0xc9108] ^= 1
boot(pair, 'expect mask 17')
pair.fill(255, 0xc9000, 0xc9100)
boot(pair, 'expect mask 17')
for (const prefs of ['SLP2xx', 'SLP1xxx', 'SLP1xx', 'SLP']) {
  const foreign = Buffer.from(original)
  sector(foreign, 0xcc000, 99, Buffer.from(prefs), 2)
  boot(foreign, 'expect prefs_locked 1\ntap EDIT\nturn K1 -1\ntap SAVE\nexpect store_writes 0')
}
const unknown = Buffer.from(original)
sector(unknown, 0xc8000, 2, Buffer.from('SLB3'))
boot(unknown, 'expect mask 16\ntap SAVE\nexpect store_writes 0')
sector(unknown, 0xc8000, 3, Buffer.concat([bank, Buffer.of(1)]))
boot(unknown, 'tap SAVE\ntap SAVE\nexpect store_writes 0')

const { flat } = await studioModule('effects')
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

const { bankFrame, parsePart, bankCrc } = await studioModule('bank')
const readBank = Array.from({ length: 32 }, (_, i) => send(bankFrame(i, i))).join('\n')
const pushBank = Array.from({ length: 32 }, (_, i) => send(bankFrame(i, i, bank)))
writeFileSync(
  dir + '/bank-transfer.txt',
  `wait 500
tap GLO
wait 50
shot idle.png
${pushBank.slice(0, 30).join('\n')}
wait 50
shot progress.png
tap HOME
expect user_count 0
expect store_writes 0
sysex_log out:staged.bin
${pushBank[0]}
${send(frame(5, 33, [], 2))}
${send(frame(13, 34, [], 2))}
${pushBank.slice(1).join('\n')}
sysex_log off
expect user_count 0
expect store_writes 0
wait 60
shot restore.png
tap SEL
tap SAVE
expect store_writes 1
expect user_count 1
sysex_log out:bank.bin
${readBank}
sysex_log off
reboot
wait 600
expect mask 17
expect link 0
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/bank-transfer.txt', dir], { stdio: 'inherit' })
assert.notDeepEqual(readFileSync(dir + '/idle.png'), readFileSync(dir + '/progress.png'))
const acks = readFileSync(dir + '/staged.bin')
assert.equal(acks.length, 32 * 18)
for (let i = 0; i < 32; i++) {
  const part = parsePart(acks.subarray(i * 18, (i + 1) * 18), i, i, true)
  assert.equal(part?.crc, bankCrc(bank))
}
const exportData = readFileSync(dir + '/bank.bin')
assert.equal(exportData.length, 32 * 102)
for (let i = 0; i < 32; i++) {
  const response = parsePart(exportData.subarray(i * 102, (i + 1) * 102), i, i, false)
  assert.equal(response.crc, bankCrc(bank))
  assert.deepEqual([...response.record], [...bank.subarray(8 + i * 84, 8 + (i + 1) * 84)])
}

const broken = Buffer.from(bank)
broken[8 + 10] ^= 1
const brokenParts = Array.from({ length: 32 }, (_, i) => send(bankFrame(i, i, broken)))
writeFileSync(
  dir + '/interrupted.txt',
  `wait 500
tap GLO
${brokenParts.join('\n')}
expect user_count 0
expect store_writes 0
${pushBank.slice(0, 8).join('\n')}
tap GLO
tap GLO
${pushBank.slice(8).join('\n')}
expect user_count 0
expect store_writes 0
${pushBank.join('\n')}
tap SEL
press HOME
press SAVE
wait 40
release SAVE
release HOME
wait 40
expect user_count 0
expect store_writes 0
${pushBank.join('\n')}
wait 20100
expect user_count 0
expect store_writes 0
tap PLAY
${pushBank.join('\n')}
tap SEL
tap SAVE
expect playing 1
expect store_writes 0
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/interrupted.txt', dir], { stdio: 'inherit' })

// Future extension bytes must not be silently erased by the current firmware.
const future = Buffer.from(bank)
future[5] = 1
sector(unknown, 0xc8000, 4, future)
boot(unknown, 'expect mask 16\ntap SAVE\ntap SAVE\nexpect store_writes 0')

// A and B have both read revision 1. Only the first editor may commit to RAM.
const firstEdit = { ...v2, fx: { ...v2.fx, mode: 'random', motion: 53 } }
const secondEdit = { ...v2, fx: { ...v2.fx, mode: 'drone' } }
const unknownMode = setFrame(secondEdit, 11, 2)
unknownMode[83] = 34
unknownMode[86] = -unknownMode.slice(1, 86).reduce((a, b) => a + b, 0) & 127
writeFileSync(
  dir + '/motion.txt',
  `wait 500
${send(setFrame(firstEdit, 7, 1))}
expect mode 0
tap GLO
sysex_log out:motion.bin
${send(setFrame(firstEdit, 8, 1))}
expect mode 3
expect motion 53
${send(setFrame(secondEdit, 9, 1))}
expect mode 3
${send(unknownMode)}
expect mode 3
expect store_writes 0
tap ARP
turn K1 -1
wait 60
expect mode 2
${send(getFrame(10, 2))}
sysex_log off
tap GLO
tap SAVE
reboot
wait 600
expect mode 2
expect motion 53
expect link 0
expect playing 0
tap GLO
sysex_log out:profile-bank.bin
${send(bankFrame(19, 0))}
sysex_log off
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/motion.txt', dir], { stdio: 'inherit' })
const motion = readFileSync(dir + '/motion.bin')
assert.equal(motion.length, 3 * 88)
assert.deepEqual(readState(motion.subarray(0, 88), 8, initialStudio).fx, firstEdit.fx)
assert.equal(motion[88 + 7], 4)
assert.equal(motion[88 + 83], 26)
assert.equal(readState(motion.subarray(176), 10, initialStudio).fx.mode, 'evolve')
assert.equal(parsePart(readFileSync(dir + '/profile-bank.bin'), 19, 0, false).record[83], 18)

// A full bank mixes previous Classic slots and all new motion tags.
const full = Buffer.from(bank)
full[4] = 31
for (let i = 0; i < 32; i++) {
  const offset = 8 + 84 * i
  bank.copy(full, offset, 8, 92)
  full[offset + 83] = [2, 10, 18, 26][i % 4]
  full[offset + 64] = i
}
const uploadAll = Array.from({ length: 32 }, (_, i) => send(bankFrame(i, i, full)))
writeFileSync(
  dir + '/full-bank.txt',
  `wait 500
tap GLO
${uploadAll.join('\n')}
expect store_writes 0
tap SEL
tap SAVE
expect store_writes 1
reboot
wait 600
expect user_count 32
expect slot 32
expect mode 3
expect link 0
tap GLO
sysex_log out:full.bin
${readBank}
sysex_log off
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/full-bank.txt', dir], { stdio: 'inherit' })
const returned = readFileSync(dir + '/full.bin')
assert.equal(returned.length, 32 * 102)
for (let i = 0; i < 32; i++) {
  const p = parsePart(returned.subarray(i * 102, (i + 1) * 102), i, i, false)
  assert.equal(p.crc, bankCrc(full))
  assert.equal(p.last, 31)
  assert.deepEqual(p.record, full.subarray(8 + i * 84, 92 + i * 84))
}

const diagnostic = (id) => frame(5, id, [], 2)
const corrupt = diagnostic(8)
corrupt[9] ^= 1
writeFileSync(
  dir + '/diagnostics.txt',
  `wait 500
sysex_log out:diagnostics.bin
${send(diagnostic(1))}
tap GLO
${send(corrupt)}
${send(frame(5, 2, []))}
${send(frame(5, 3, [0], 2))}
${send(diagnostic(4))}
tap PLAY
wait 1000
${send(diagnostic(5))}
tap PLAY
wait 200
${send(diagnostic(6))}
tap PLAY
wait 100
${send(diagnostic(7))}
tap GLO
${send(diagnostic(9))}
expect link 0
expect playing 1
expect dirty 0
expect store_writes 0
sysex_log off
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/diagnostics.txt', dir], { stdio: 'inherit' })
const reports = readFileSync(dir + '/diagnostics.bin')
assert.equal(reports.length, 4 * 93)
const [idle, running, stopped, restarted] = Array.from({ length: 4 }, (_, i) =>
  parseDiagnostics(reports.subarray(93 * i, 93 * (i + 1)), i + 4),
)
assert.equal(idle.source, 'host')
assert.equal(idle.jedec, null)
assert.equal(idle.activeBlocks, 0)
assert.equal(idle.playing, false)
assert.equal(running.playing, true)
assert.ok(running.activeBlocks > 150)
assert.equal(stopped.playing, false)
assert.ok(stopped.activeBlocks >= running.activeBlocks)
assert.ok(stopped.peakTicks >= running.peakTicks)
assert.ok(restarted.activeBlocks > 0 && restarted.activeBlocks < running.activeBlocks)
assert.equal(restarted.revision, idle.revision)
console.log('Read-only diagnostics, Link gating and PLAY counter lifetime OK')

const runQuery = (id) => frame(13, id, [], 2)
const damagedRun = runQuery(2)
damagedRun[9] ^= 1
writeFileSync(
  dir + '/last-run.txt',
  `wait 500
sysex_log out:last-run.bin
${send(runQuery(1))}
tap GLO
${send(damagedRun)}
${send(frame(13, 2, []))}
${send(frame(13, 3, [0], 2))}
${send(runQuery(4))}
turn PRESET 63
wait 60
tap SEL
tap ENV
turn K1 1
wait 60
expect session 1
tap PLAY
wait 200
${send(runQuery(5))}
${send(getFrame(10, 2))}
wait 1400
${send(runQuery(6))}
tap GLO
wait 58500
expect playing 0
expect frames 2646000
expect timer_ended 1
${send(runQuery(7))}
tap GLO
${send(runQuery(8))}
wait 200
${send(runQuery(9))}
tap PLAY
wait 100
tap PLAY
${send(runQuery(11))}
tap GLO
expect link 0
expect store_writes 0
sysex_log off
`,
)
execFileSync(dir + '/sol-1_host', [dir + '/last-run.txt', dir], { stdio: 'inherit' })
const runBytes = readFileSync(dir + '/last-run.bin')
assert.equal(runBytes.length, 6 * 123 + 88)
const readRun = (offset, id) => parseSessionReport(runBytes.subarray(offset, offset + 123), id)
const emptyRun = readRun(0, 4)
assert.equal(emptyRun.playNumber, 0)
assert.equal(emptyRun.activeFrames, 0)
const firstRun = readRun(123, 5)
assert.equal(firstRun.playing, true)
assert.equal(firstRun.source, 'host')
assert.equal(firstRun.recentSceneBlocks, 0)
assert.equal(firstRun.captureBlocks, 0)
assert.equal(firstRun.build, idle.build)
const afterGet = readRun(246 + 88, 6)
assert.equal(afterGet.recentSceneBlocks, 172)
assert.equal(afterGet.activeBlocks, afterGet.linkBlocks)
const timed = readRun(369 + 88, 8)
assert.deepEqual(timed, readRun(492 + 88, 9))
assert.equal(timed.playNumber, 1)
assert.equal(timed.playing, false)
assert.equal(timed.timerEnded, true)
assert.equal(timed.activeFrames, 2646000)
assert.equal(timed.activeBlocks, Math.ceil(2646000 / 256))
assert.equal(timed.nineLayerBlocks, timed.activeBlocks)
assert.equal(timed.allFxBlocks, timed.activeBlocks)
assert.ok(timed.linkBlocks < timed.activeBlocks)
assert.equal(timed.recentSceneBlocks, 172)
assert.ok(timed.fxPeaks[7].peakTicks > 0)
assert.ok(timed.fxPeaks.slice(0, 7).every((p) => p.peakTicks === null))
const manual = readRun(615 + 88, 11)
assert.equal(manual.playNumber, 2)
assert.equal(manual.timerEnded, false)
assert.ok(manual.activeFrames > 0 && manual.activeFrames < 22050)
assert.equal(manual.recentSceneBlocks, 0)
console.log('Last session report: Link gating, playback, polling, natural and manual stops OK')

// A tuned layer and a disabled fork must survive the actual firmware parser.
{
  const { plain } = await studioModule('tuning')
  const tuning = Array.from({ length: 9 }, () => ({ ...plain }))
  tuning[4] = { ...plain, tone: 2 }
  tuning[6] = { tone: 14, octave: -2, cents: 1, warm: true }
  const bytes = setFrame({ ...initialStudio, tuning }, 42, 1)
  writeFileSync(dir+'/tuned.txt', [
    'wait 600', 'tap GLO', 'sysex_log out:tuned.bin', send(bytes),
    'expect tuning 2', 'expect mask 16', 'tap PLAY', 'wait 300',
    'expect playing 1', 'sysex_log off', '',
  ].join('\n'))
  execFileSync(dir+'/sol-1_host', [dir+'/tuned.txt',dir], {stdio:'inherit'})
  const result = readState(readFileSync(dir+'/tuned.bin'),42,initialStudio)
  assert.deepEqual(result?.tuning,tuning)
  assert.deepEqual(setFrame(result,42,1),bytes)
}

// Studio exports a hardware bank without a connected device. Check all
// 32 parts against firmware validation, physical confirmation and reboot.
{
  const { deviceBank, parseBank } = await studioModule('bank')
  const { makePreset } = await studioModule('presets')
  const { plain } = await studioModule('tuning')
  const tuning = Array.from({length:9}, () => ({ ...plain, tone: 1 }))
  const file = deviceBank([makePreset('U06', { ...initialStudio, tuning })])
  const payload = parseBank(file)
  const commands = Array.from({length:32},(_,i) => send(bankFrame(i,i,payload)))
  writeFileSync(dir+'/cosmic-bank.txt', [
    'wait 600', 'tap GLO', ...commands, 'expect store_writes 0', 'tap SEL',
    'tap SAVE', 'expect store_writes 1', 'reboot', 'wait 600',
    'expect user_count 1', 'expect tuning 1', 'expect mask 16', '',
  ].join('\n'))
  execFileSync(dir+'/sol-1_host',[dir+'/cosmic-bank.txt',dir],{stdio:'inherit'})
}
