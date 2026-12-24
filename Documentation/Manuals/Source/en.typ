// English Typst body — keep in sync with fr.typ structure.
#import "theme.typ": callout, shot

= 1. Welcome to the Matrix-Simulator
<1-welcome-to-the-matrix-simulator>

The #strong[Matrix-Simulator] is a small standalone application that behaves, over MIDI, like an Oberheim #strong[Matrix-1000], #strong[Matrix-6] or #strong[Matrix-6R]. It was written so that a MIDI editor — first of all the #strong[Matrix-Control] — can detect a Matrix machine when the real synthesizer is not on the desk: at home, on the road, or while developing.

The Matrix-Simulator does #strong[not] produce sound and does #strong[not] edit patches. It answers the identification questions that an editor sends, then waits. Everything else (notes, patch dumps, Master editing) stays with the real synth, or simply does not happen.

#shot("01-main-window.png", [Main window of the Matrix-Simulator.], width: 72%)

== Who this manual is for
<who-this-manual-is-for>

This manual is for anyone who wants to run the Matrix-Simulator next to a MIDI editor: the author of the Matrix-Control, another developer working on a Matrix editor, or a Matrix owner who wants to try an editor without the hardware nearby.

You do not need to compile anything. Download the ZIP for your system, open the application, and connect it to your editor with virtual MIDI ports.

== Credits and contact
<credits-and-contact>

The Matrix-Simulator is published by #strong[Ten Square Software]. The version number appears in the main window, next to `(App v…)`.

= 2. What you need
<2-what-you-need>

- A computer running #strong[macOS], #strong[Windows] or #strong[Linux]
- The Matrix-Simulator application for that system
- A #strong[MIDI editor] that looks for a Matrix-1000 or Matrix-6/6R (for example the Matrix-Control)
- A #strong[virtual MIDI] link between the two applications, so they can talk on the same computer without cables

You do #strong[not] need a Matrix synthesizer, a MIDI interface, or audio cables. Those belong to real hardware sessions.

A physical MIDI interface can still be used if you prefer to route the editor and the simulator through hardware ports. Virtual ports are simpler on a single computer.

= 3. Installing the Matrix-Simulator
<3-installing-the-matrix-simulator>

The Matrix-Simulator is delivered in a #strong[ZIP archive], without an installation wizard. Extract the archive, then launch the application. There is no plugin to copy into a DAW folder.

The ZIP contains the application for your system, the `LICENSE` file, a short `README.txt`, and a `Documentation/` folder with this user manual in English and in French.

Official binaries are free to use, including for commercial music production. Redistribution limits are described in `LICENSE`.

== Installing on macOS
<installing-on-macos>

Extract the ZIP with the Finder, Archive Utility, or `ditto -x -k`. Avoid the `unzip` command-line tool: it can break the application signature.

The macOS archive is a #strong[Universal] build: the same application runs on Apple Silicon and on Intel Macs.

The application is not notarized. At first launch, macOS may block it. Open the application once, then go to #strong[System Settings] → #strong[Privacy & Security] and click #strong[Open Anyway].

== Installing on Windows
<installing-on-windows>

Enter the extracted folder and run `Matrix-Simulator.exe`.

If SmartScreen displays "Windows protected your PC", click #strong[More info], then #strong[Run anyway].

== Installing on Linux
<installing-on-linux>

Enter the extracted folder. If the system refuses to launch the application, make the file executable once:

#raw(block: true, lang: "bash", "chmod +x Matrix-Simulator\n./Matrix-Simulator")

= 4. Preparing a MIDI link
<4-preparing-a-midi-link>

The editor and the Matrix-Simulator must see each other through MIDI ports. On one computer, create a virtual MIDI path #strong[before] you expect the editor to detect a synth.

Use #strong[two distinct ports] whenever you can: one for messages going #strong[to] the simulator, and one for replies coming #strong[back] to the editor.

== macOS
<macos>

Open #strong[Audio MIDI Setup] → #strong[MIDI Studio], double-click #strong[IAC Driver], tick #strong[Device is online], and add two buses if needed (for example `Bus 1` and `Bus 2`). Other virtual MIDI tools also work, as long as both applications can open the ports.

== Windows
<windows>

Windows does not include a virtual MIDI cable by default. Install a virtual MIDI driver such as loopMIDI, then create two ports.

== Linux
<linux>

Use the virtual MIDI facilities of your setup (ALSA, JACK, or PipeWire). Create two ports that both applications can open.

= 5. Launching the Matrix-Simulator
<5-launching-the-matrix-simulator>

Launch the Matrix-Simulator. The window remembers the last profile, firmware digits and MIDI ports.

Then:

+ Choose a `Synth Profile` (#link(<7-choosing-a-synth-profile>)[section 7]).
+ Leave `Firmware (4 digits)` at `111` unless you want another version number.
+ Select `MIDI From`, then `MIDI To`.
+ Open the MIDI editor and point its ports at the simulator (#link(<8-linking-a-midi-editor>)[section 8]).

The `Status` log confirms that the simulator is listening and ready to reply.

= 6. Main window
<6-main-window>

The window is deliberately small. From top to bottom:

#figure(
  table(
    columns: (auto, 1fr),
    table.header([Control], [Role]),
    [`Options`], [Opens `Active MIDI Ports…`, where you choose which ports appear in the lists.],
    [`Synth Profile`], [Chooses which Matrix identity the simulator presents.],
    [`Firmware (4 digits)`], [Version digits sent with an identification reply. Digits only, no decimal point. `111` means version 1.11.],
    [`MIDI From`], [Port on which the simulator #strong[listens] for the editor.],
    [`MIDI To`], [Port on which the simulator #strong[replies] to the editor.],
    [`Refresh Ports`], [Reloads the MIDI port lists immediately. The simulator also refreshes them on its own every few seconds.],
    [`Clear Logs`], [Empties the `Status` area.],
    [`(App v…)`], [Version of the Matrix-Simulator.],
    [`Status`], [Dated log of ports, identification requests and replies.],
  ),
  kind: table,
)

The `MIDI From` and `MIDI To` names are from the #strong[simulator's] point of view: messages arrive #strong[from] the editor, replies go #strong[to] the editor.

= 7. Choosing a synth profile
<7-choosing-a-synth-profile>

Pick the profile that matches the machine you want the editor to believe is connected.

#figure(
  table(
    columns: (auto, 1fr),
    table.header([Profile], [Behaviour]),
    [`Matrix-1000`], [Answers an identification request as a Matrix-1000.],
    [`Matrix-6/6R (realistic)`], [Stays silent on an identification request, like many real Matrix-6/6R units. When the editor then asks for Master parameters, the simulator sends a short discovery reply so the editor can unlock the Matrix-6 family.],
    [`Matrix-6/6R (provisional inquiry)`], [Answers an identification request as a Matrix-6/6R. Useful when you want the simpler identification path.],
    [`Unknown Device`], [Answers as an Oberheim-family machine that is neither a Matrix-1000 nor a Matrix-6/6R. Useful to check how an editor treats an unexpected identity.],
  ),
  kind: table,
)

For everyday work with the Matrix-Control, start with `Matrix-1000`. Use `Matrix-6/6R (realistic)` when you want to exercise the fallback path that the Matrix-Control uses after a silent identification.

The firmware field accepts up to four digits. If you leave it empty, the simulator restores `111`.

= 8. Linking a MIDI editor
<8-linking-a-midi-editor>

Cross the ports. The editor's MIDI #strong[output] goes to the simulator's `MIDI From`. The editor's MIDI #strong[input] comes from the simulator's `MIDI To`.

#raw(block: true, lang: none, "Editor MIDI Out  -->  Simulator \"MIDI From\"\nEditor MIDI In   <--  Simulator \"MIDI To\"")

With the #strong[Matrix-Control], whose `SYNTH FROM` / `SYNTH TO` labels stay synth-centric, that means crossing the port picks between the two applications:

- Matrix-Control `SYNTH TO` → the same virtual port as the simulator's `MIDI From`
- Matrix-Control `SYNTH FROM` → the same virtual port as the simulator's `MIDI To`

Then ask the editor to detect the synth, or simply let it send its usual identification request.

- With `Matrix-1000`, `Matrix-6/6R (provisional inquiry)` or `Unknown Device`, the editor should receive an identification reply that matches the profile.
- With `Matrix-6/6R (realistic)`, identification stays silent. After the Matrix-Control waits, it asks for Master parameters; the simulator replies, and the Matrix-Control can unlock the Matrix-6 family.

Keep the Matrix-Simulator open while you use the editor. Closing it removes the virtual machine.

= 9. Status log and MIDI ports
<9-status-log-and-midi-ports>

The `Status` log is the place to look when something does not connect. Typical lines include listening on `MIDI From`, replying on `MIDI To`, an identification reply, or a Master discovery reply.

If `MIDI From` and `MIDI To` show the #strong[same display name], the log warns you. Prefer two distinct virtual ports: a shared name often means both directions landed on one bus.

After a virtual MIDI disconnect and reconnect, the simulator tries to restore the last remembered ports.

== Active MIDI Ports
<active-midi-ports>

Choose `Options` → `Active MIDI Ports…`. Two lists appear: `Active MIDI inputs` and `Active MIDI outputs`. Untick the ports you do not want to see in `MIDI From` and `MIDI To`. This keeps long system lists readable.

= 10. What the simulator does not do
<10-what-the-simulator-does-not-do>

The Matrix-Simulator is an identification stand-in. It does not:

- play notes or generate audio
- store, load or edit patches
- edit Master parameters beyond the short discovery reply used by the realistic Matrix-6/6R profile
- replace a real Matrix-1000, Matrix-6 or Matrix-6R for sound design

If the editor needs a full synth conversation after detection, connect the real machine.

= 11. Troubleshooting
<11-troubleshooting>

#figure(
  table(
    columns: (0.85fr, 1.15fr),
    table.header(repeat: true, [Symptom], [What to do]),
    [The editor never finds a synth], [Check that both applications are open, that `MIDI From` and `MIDI To` are not `(none)`, and that the editor ports are crossed as in #link(<8-linking-a-midi-editor>)[section 8]. Create or enable the virtual MIDI ports first (#link(<4-preparing-a-midi-link>)[section 4]).],
    [`MIDI From` or `MIDI To` stays empty], [Click `Refresh Ports`. Open `Options` → `Active MIDI Ports…` and make sure the ports you need are ticked.],
    [The log says MIDI To is not open], [Select a `MIDI To` port. The simulator cannot reply without it.],
    [The log warns about the same display name], [Choose two distinct virtual ports for `MIDI From` and `MIDI To`.],
    [Matrix-6/6R realistic: the editor waits, then connects], [That wait is expected. The realistic profile ignores identification and answers the later Master request.],
    [macOS blocks the application], [Extract with the Finder or Archive Utility, then use #strong[Open Anyway] in #strong[Privacy & Security] (#link(<installing-on-macos>)[section 3]).],
    [Windows SmartScreen warning], [Click #strong[More info], then #strong[Run anyway] (#link(<installing-on-windows>)[section 3]).],
  ),
  kind: table,
)

= 12. Lexicon
<lexicon>

#figure(
  table(
    columns: (auto, 1fr),
    table.header([Term], [Definition]),
    [#strong[Active MIDI Ports]], [`Options` window that filters which MIDI ports appear in `MIDI From` and `MIDI To`.],
    [#strong[Device Inquiry]], [Standard MIDI identification request. An editor asks "who is there?"; a machine that supports it replies with its identity.],
    [#strong[Firmware]], [Version number of a synth. In the simulator, typed as up to four digits (`111` for 1.11).],
    [#strong[IAC Driver]], [Virtual MIDI driver built into macOS. Enabled in Audio MIDI Setup.],
    [#strong[Master]], [Global settings of a Matrix synth, distinct from a patch. The realistic Matrix-6/6R profile answers a Master request with a short discovery reply.],
    [#strong[Matrix-1000]], [Oberheim rack synthesizer. Default profile of the Matrix-Simulator.],
    [#strong[Matrix-6 / Matrix-6R]], [Keyboard and rack members of the same Oberheim family. Two simulator profiles cover them.],
    [#strong[MIDI]], [Protocol that lets instruments, computers and software exchange notes and commands.],
    [#strong[MIDI editor]], [Software that talks to a synth over MIDI, such as the Matrix-Control.],
    [`MIDI From` / `MIDI To`], [Simulator ports: listen from the editor / reply to the editor.],
    [#strong[Standalone application]], [Program launched on its own, not as a plugin inside a DAW.],
    [`SYNTH FROM` / `SYNTH TO`], [Matrix-Control labels for the ports from / to the synth. Cross them with the simulator ports (#link(<8-linking-a-midi-editor>)[section 8]).],
    [#strong[SysEx]], [Detailed MIDI messages specific to a brand or model (#emph[System Exclusive]). Identification and Master messages travel this way.],
    [#strong[Virtual MIDI port]], [Software MIDI cable inside the computer, used when two applications must talk without a hardware interface.],
  ),
  kind: table,
)

= 13. Report an error
<report-an-error>

Spotted an inconsistency between what you see on screen and this user manual? Write to #link("mailto:tensquaresoftware@gmail.com?subject=Matrix-Simulator%20-%20About%20the%20user%20manual")[tensquaresoftware\@gmail.com].

Please indicate the software version (`(App v…)` in the main window), your system, the `Synth Profile` in use, and a screenshot of the `Status` log if it clarifies the problem.

Thank you for your contribution! :-)
