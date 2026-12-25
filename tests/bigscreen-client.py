# SPDX-License-Identifier: MPL-2.0
"""Optional offline check against a local checkout of pfkellogg/fm1-big-screen.
Run after tests/screen.py. Compile only the original display decoder and request
encoder. No GUI, audio, dependency downloads, installer or MIDI device access.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile
from screen import HOST, frame, Viewer, messages

REVISION = '43e5822477058d6af9f700f6061cd9051457b8b9'
args = argparse.ArgumentParser(description=__doc__)
args.add_argument('client',type=Path)
args.add_argument('capture',nargs='*',type=Path)
opt = args.parse_args()
files = opt.capture or [HOST/f'view{i}.bin' for i in range(11)]
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    for name in ('screen','fm1base','install'):
        source = subprocess.check_output(['git','show',f'{REVISION}:src/{name}.rs'],cwd=opt.client,text=True)
        if name=='install':
            source = source[source.index('fn pack7('):source.index('/// An updater reply:')]
        (root/f'{name}.rs').write_text(source)
    (root/'check.rs').write_text('''
mod screen;
mod fm1base;
mod install;
mod knobs {
    #[derive(Debug,Default,PartialEq)]
    pub struct Lights { pub btns:u16, pub keys:u32, pub glow_btns:u16, pub glow_keys:u32 }
}
fn main() {
    use std::io::Write;
    let mut out=std::io::stdout().lock();
    for op in 0..3 { out.write_all(&fm1base::request(op)).unwrap(); }
    let mut s=screen::Screen::default();
    let state=fm1base::State::default();
    for path in std::env::args().skip(1) {
        for msg in std::fs::read(path).unwrap().split_inclusive(|&b| b==247) {
            assert!(matches!(fm1base::apply(&mut s,msg,&state),fm1base::Got::Hello|fm1base::Got::Lights(_)|fm1base::Got::Painted));
        }
        assert!(!state.missed.load(std::sync::atomic::Ordering::Relaxed));
        for &pixel in s.pixels.iter() { out.write_all(&pixel.to_be_bytes()).unwrap(); }
    }
}
''')
    subprocess.run(['rustc','--edition=2021','-Adead_code','check.rs'],cwd=root,check=True)
    data = subprocess.check_output([root/'check',*files])
    assert data[:36]==b''.join(frame(80,[op]) for op in range(3))
    view = Viewer()
    for i,path in enumerate(files):
        for msg in messages(path.read_bytes()):
            view.apply(msg)
        assert data[36+115200*i:36+115200*(i+1)]==b''.join(x.to_bytes(2,'big') for x in view.pixels)
    print(f'Big Screen 1.4.2 decoder matched {len(files)} captures, {view.frames} fragments')
