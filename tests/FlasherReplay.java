// SPDX-License-Identifier: MPL-2.0
// Optional end-to-end wire test against the Flasher's unmodified shared-jvm.jar.
import java.nio.file.*;
import java.util.*;
import javax.imageio.ImageIO;
import kotlin.Unit;
import pl.ekim.fm1_flasher.*;

class FlasherReplay {
    static final Path host = Path.of("app/build/host");
    static final HexFormat hex = HexFormat.ofDelimiter(" ");

    static String send(byte[] b) {
        return "sysex " + hex.formatHex(b) + "\n";
    }

    static void replay(PanelProtocol protocol, String name, int chunk) throws Exception {
        byte[] raw = Files.readAllBytes(host.resolve(name + ".bin"));
        var parser = new MidiStreamParser((bytes, note) -> {
            if (!note.isEmpty()) throw new AssertionError(note);
            protocol.decode(bytes);
            if (protocol.getNeedsRefresh()) throw new AssertionError("Gap in " + name);
            return Unit.INSTANCE;
        });
        for (int i=0; i<raw.length; i+=chunk)
            parser.accept(Arrays.copyOfRange(raw, i, Math.min(i+chunk, raw.length)));
        parser.finish();
        var frame = Objects.requireNonNull(protocol.frame(), name);
        var image = ImageIO.read(host.resolve(name + ".png").toFile());
        for (int i=0; i<240*240; i++) {
            int diff = frame.getPixels()[i] ^ image.getRGB(i%240, i/240);
            if ((diff & 0xf8fcf8) != 0) throw new AssertionError(name + " pixel " + i);
        }
    }

    static void session(PanelProtocol protocol, boolean control) throws Exception {
        var script = new StringBuilder("wait 600\ntap EDIT\nturn K3 1\n");
        if (control) script.append("turn K3 1\n");
        script.append("tap HOME\nsysex_log out:request.bin\n").append(send(protocol.hello(true)));
        script.append("wait 850\nshot request.png\nsysex_log off\n");
        run(script);
        replay(protocol,"request",3);
        boolean base = protocol instanceof Fm1BaseMirror;
        if (base && protocol.getRemoteAvailable()!=control) throw new AssertionError("CONTROL");
        if (!control) return;

        // Exercise the real client's one-in-flight policy and the device's ACKs.
        var actions = List.of(new PanelAction(new ControlId(PanelKind.ENCODER,0),1),
            new PanelAction(new ControlId(PanelKind.BUTTON,12),1),
            new PanelAction(new ControlId(PanelKind.BUTTON,12),0),
            new PanelAction(new ControlId(PanelKind.KEY,26),1),
            new PanelAction(new ControlId(PanelKind.KEY,26),0));
        for (int i=0; i<actions.size(); i++) {
            var direct = protocol.encode(actions.get(i));
            var next = base ? Objects.requireNonNull(protocol.pollRemote(i*100L)) : direct.get(0);
            script.append("sysex_log out:step").append(i).append(".bin\n")
                .append(send(next)).append("wait 60\nsysex_log off\n");
            if (i==0) script.append("expect channel 5\n");
            else script.append("expect playing 1\nexpect external ").append(i==3 ? 67108864 : 0).append("\n");
            // Recreate the same device session up to the latest packet.
            run(script);
            var parser = new MidiStreamParser((bytes, note) -> {
                if (!note.isEmpty()) throw new AssertionError(note);
                protocol.decode(bytes);
                return Unit.INSTANCE;
            });
            parser.accept(Files.readAllBytes(host.resolve("step"+i+".bin")));
            parser.finish();
        }
        if (protocol.pollRemote(1000)!=null) throw new AssertionError("Missing ACK");
    }

    static void run(StringBuilder script) throws Exception {
        var path = host.resolve("replay.txt");
        Files.writeString(path,script+"expect store_writes 0\n");
        var p = new ProcessBuilder(host.resolve("sol-1_host").toString(),path.toString(),host.toString())
            .redirectErrorStream(true).start();
        String log = new String(p.getInputStream().readAllBytes());
        if (p.waitFor()!=0) throw new AssertionError(log);
    }

    public static void main(String[] args) throws Exception {
        if (args.length==1 && args[0].equals("--emulator")) {
            replay(new BigScreenV2(),"emubs",3);
            replay(new BigScreenV1(),"emufs",3);
            replay(new Fm1BaseMirror(InstrumentModel.FM1),"emubase",3);
            System.out.println("FWSC on fm1-live USB: all three Flasher JVM decoders match every LCD pixel");
            return;
        }
        for (int chunk: new int[]{1,3,16,512}) {
            for (var proto: List.of(new BigScreenV1(),new BigScreenV2())) {
                String mode = proto instanceof BigScreenV1 ? "fs" : "bs";
                for (String phase: List.of("start","delta"))
                    replay(proto,mode+phase,chunk);
                replay(mode.equals("fs") ? new BigScreenV1() : new BigScreenV2(),mode+"refresh",chunk);
            }
        }
        session(new BigScreenV2(),false);
        session(new BigScreenV1(),false);
        session(new BigScreenV1(),true);
        session(new Fm1BaseMirror(InstrumentModel.FM1),false);
        session(new Fm1BaseMirror(InstrumentModel.FM1),true);
        System.out.println("Flasher JVM: real probes, MIDI chunks, LCD, permissions, actions and ACKs OK");
    }
}
