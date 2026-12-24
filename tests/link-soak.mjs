// SPDX-License-Identifier: MPL-2.0
// Exercise the real Studio codecs and the host capture path. No hardware ports.
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { mkdtempSync, readFileSync, rmSync, symlinkSync, writeFileSync } from 'node:fs'
import { devNull } from 'node:os'
import { join } from 'node:path'
import { studioModule } from './studio.mjs'

const { frame, getFrame, readState, parseSessionReport } = await studioModule('link')
const { initialStudio } = await studioModule('presets')

const host = 'app/build/host'
const work = mkdtempSync(join(host, 'link-soak-'))
const sysex = (bytes) => 'sysex ' + Buffer.from(bytes).toString('hex').match(/../g).join(' ')
const count = 12000
// A host sysex command advances the simulated clock by 1 ms.
const polls = Array.from({ length: count }, (_, i) => sysex(getFrame(i & 127, 2)) + '\nwait 149')
try {
  // Exercise usb_rec without retaining 30 minutes of samples.
  symlinkSync(devNull, join(work, 'sink'))
  const script = join(work, 'traffic.txt')
  writeFileSync(
    script,
    `wait 600
turn PRESET 63
wait 60
tap SEL
expect mask 511
expect mode 3
tap ENV
turn K1 4
wait 50
expect session 4
tap GLO
expect link 1
usb_rec sink
sysex_log out:traffic.bin
tap PLAY
${polls.join('\n')}
wait 200
expect playing 0
expect timer_ended 1
usb_recstop
${sysex(frame(13, 77, [], 2))}
sysex_log off
tap GLO
expect link 0
expect store_writes 0
peakreset
wait 100
expect peak_db_max -90
`,
  )
  execFileSync(join(host, 'sol-1_host'), [script, work], { stdio: 'inherit' })
  const bytes = readFileSync(join(work, 'traffic.bin'))
  assert.equal(bytes.length, count * 88 + 123)
  const first = bytes.subarray(9, 86)
  for (let i = 0; i < count; i++) {
    const reply = bytes.subarray(i * 88, i * 88 + 88)
    const state = readState(reply, i & 127, initialStudio)
    assert.equal(state?.selected.length, 9)
    assert.deepEqual(reply.subarray(9, 86), first)
  }
  const run = parseSessionReport(bytes.subarray(count * 88), 77)
  assert.equal(run.source, 'host')
  assert.equal(run.timerEnded, true)
  assert.equal(run.activeFrames, 44100 * 1800)
  assert.equal(run.activeBlocks, 310079)
  for (const key of ['captureBlocks', 'linkBlocks', 'nineLayerBlocks', 'allFxBlocks'])
    assert.equal(run[key], run.activeBlocks, key)
  // PLAY key release precedes the first poll. No gap beyond 250 ms allowed.
  assert.ok(run.activeBlocks - run.recentSceneBlocks <= Math.ceil((44100 * 0.25) / 256))
  assert.equal(run.saturated, false)
  writeFileSync(join(host, 'link-soak.json'), JSON.stringify(run, null, 2) + '\n')
  console.log(
    `Simulated 30 min F32, ${count} stable replies, ${run.captureBlocks} capture blocks, ${run.recentSceneBlocks} with recent scene traffic`,
  )
} finally {
  rmSync(work, { recursive: true, force: true })
}
