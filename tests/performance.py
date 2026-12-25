# SPDX-License-Identifier: MPL-2.0
from screen import frame, HOST
import subprocess

def send(packet):
    return 'sysex '+packet.hex(' ')+'\n'

def remote(op,a,v,seq=1):
    return send(frame(84,[seq,op,a,v,0]))

hello=send(frame(80,[2]))
script='''wait 600
midi USB C0 3F
wait 60
expect slot 64
expect mask 511
tap EDIT
tap SEL
midi USB B0 4A 40
wait 60
expect learn_cc 74
expect level 50
'''+'midi USB F8\nwait 23\n'*25+'''expect bpm 100
turn K4 1
expect clock_send 1
tap HOME
turn K1 1
expect midi_out 1
tap SEL
tap PLAY
key 1 down
wait 150
key 1 up
wait 100
expect midi_out >2
expect clocks_out >2
midi USB 90 47 64
wait 50
expect external 262144
midi USB 80 47 00
wait 50
expect external 0
tap PLAY
tap HOME
'''
for link in range(2):
    if link: script+='tap GLO\n'
    for mode in range(3):
        script+='tap EDIT\nturn K3 -1\n'+'turn K3 1\n'*mode+'tap HOME\ntap PLAY\n'+hello+'wait 60\n'
        script+=remote(2,1,1)+remote(1,5,1,2)+f'wait 60\nexpect external {2 if mode==2 else 0}\nexpect link {link}\n'
        script+='usb unplug\nwait 100\nexpect external 0\nexpect playing 1\nusb plug\nwait 100\ntap PLAY\n'
script+=hello+"wait 60\ntap PLAY\n"+remote(2,2,1,7)+"wait 60\nexpect external 4\nwait 6100\nexpect external 0\nexpect playing 1\ntap PLAY\n"
script+="tap EDIT\nturn K4 -1\ntap HOME\nusb unplug\nwait 60\n"+"midi TRS F8\nwait 18\n"*25+"expect bpm 125\nusb plug\nwait 60\n"
script+='reboot\nwait 600\nexpect screen 0\nexpect control 0\nexpect link 0\nexpect store_writes 0\n'
path=HOST/'performance.txt'
path.write_text(script)
subprocess.run([HOST/'sol-1_host',path,HOST],check=True)
