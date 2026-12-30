"""Adapt the pinned Android port in the build tree. Never alter the BF2 client or the donor Java tree."""
from pathlib import Path
import subprocess
import sys

root = Path(sys.argv[1])
source = root / 'android/app/src/main/java/io/github/sami16kazah/openbf2'
out = root / 'out/thor/java'
out.mkdir(parents=True, exist_ok=True)


def between(text, start, end, replacement=''):
    first = text.index(start)
    return text[:first] + replacement + text[text.index(end, first):]


def activity(text):
    # Retain upstream's JNI names / HUD, dispatch, crash logs and mode selection.
    # RealityHost owns the offline-only launch instead of the mod switcher.
    text = text.replace('extends SDLActivity', 'extends RealityHost')
    text = between(text, '    /** A restart the engine asked for', '        super.onCreate(saved);',
                   '    @Override protected void onCreate(Bundle saved) {\n')
    text = between(text, '        try {\n            // LAN games', '        nativeReady = true;')
    text = between(text, '    /** The mod the launcher picked', '    static void placeHudPointer')
    text = text.replace('    private WifiManager.MulticastLock lan;\n', '')
    text = text.replace('        if (lan != null && lan.isHeld()) lan.release();\n', '')
    text = text.replace('FpsPad.projectReality = isPr(played);', 'FpsPad.projectReality = true;')
    text = text.replace('openbf2.log', 'project-reality.log').replace('openbf2.prev.', 'project-reality.prev.')
    text = text.replace('openbf2.crash-', 'project-reality.crash-')
    text = text.replace('new File(getExternalFilesDir(null),', 'new File(SetupActivity.storage(this),')
    text = text.replace('        nativeSetGameDir(', '        if (!nativeSetGameDir(')
    text = text.replace('"project-reality.log").getAbsolutePath());',
                        '"project-reality.log").getAbsolutePath())) { finish(); return; }')
    text = text.replace('    private FpsPad pad;', '    private FpsPad pad;\n    private PrHud tactical;')
    text = text.replace('        ui.post(poll);', '''        tactical = new PrHud(this, mLayout);
        com.mackillergr.bf2.BotActivityView.attach(this);''')
    text = text.replace('            ui.postDelayed(this, 50);', '''            tactical.update(inGame != 0 && !pad.editing(), hud, states);
            ui.postDelayed(this, inGame == 0 && hud < 0 ? 120 : 50);''')
    marker = '    @Override\n    protected void onDestroy()'
    text = text.replace(marker, '''
    @Override protected void onPause() {
        ui.removeCallbacks(poll);
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (tactical != null) {
            ui.removeCallbacks(poll);
            ui.post(poll);
        }
    }

''' + marker)
    for required in ('tactical.update(', 'new PrHud(', 'ui.post(poll);'):
        if text.count(required) != 1:
            raise RuntimeError('Recheck the PR HUD integration in GameActivity')
    return text


names = ('FpsPad LayoutEditor Graphics InnoInstaller Lzma PrFolder PrImport PrMatch SourceFolder '
         'TouchLayout TouchSettings GameActivity ModPython').split()
for name in names:
    java = (source / (name + '.java')).read_text(encoding='utf8')
    if name == 'GameActivity':
        java = activity(java)
    if name in ('PrFolder', 'PrImport'):
        java = java.replace('ModImport.Progress', 'RealityData.Progress')
        java = java.replace(' + (move ? "" : " (Move needs less)")', '')
    if name == 'PrImport':
        java = java.replace('static String place(String path) {',
                            'static String place(String path) {\n        if (!RealityData.safe(path)) return null;')
        java = java.replace('FOLDER + "/" + path.substring(MOD.length())',
                            'RealityData.destination(path.substring(MOD.length()))')
    if name == 'SourceFolder':
        java = java.replace('this.id = id;', 'RealityData.checkName(name);\n            this.id = id;')
    if name == 'TouchSettings':
        java = java.replace('PREFS = "touch"', 'PREFS = "pr-touch"')
    if name == 'PrMatch':
        java = java.replace('if (!desc.isFile()', 'if (!RealityData.mapFolder(f.getName()) || '
                            'desc.length() > 1048576L || !desc.isFile()')
    (out / (name + '.java')).write_text(java, encoding='utf8')

subprocess.run(['patch', '--batch', '--fuzz=0', '-p0', '-i', str(Path(__file__).resolve().with_name('FpsPad.patch'))],
               cwd=out, check=True)
