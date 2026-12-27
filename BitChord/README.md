# BitChord queue bridge (optional)

Continue Playing is off by default. The bridge lets the Windows Explorer mod read the current BitChord queue and select tracks through a local named pipe. It sets the process media identity to BitChord.exe. It uses private BitChord desktop classes, so an application update can break compatibility.

The bridge requests only supplied thumbnail URLs on permitted HTTPS image hosts. Aggregate cache counters go to the Java temporary directory in JunkiQueue308-counts.txt.

## Local build

Use a JDK 21 shell with BitChord installed and an ASM 9.x core jar compatible with the installed class files saved as asm.jar here. Run in a clean directory with these sources.

~~~powershell
$cp = "$env:LOCALAPPDATA\BitChord\app\*;asm.jar"
javac --release 21 -proc:none -cp $cp -d classes JunkiQueue.java
javac --release 21 -proc:none -cp "classes;$cp" -d tests QA.java
java -cp "tests;classes;$cp" QA
Push-Location classes
jar xf ../asm.jar org/objectweb/asm
Pop-Location
"Premain-Class: JunkiQueue" | Set-Content manifest.txt -Encoding ascii
jar cfm JunkiQueue300.jar manifest.txt -C classes .
~~~

Check each step for errors. The test runs locally with generated images. The filename retains the original protocol version. The resulting local jar includes ASM. Retain its license if redistributing.

## Enable or remove

Quit BitChord including its tray process. Back up BitChord.cfg and any existing JunkiQueue300.jar in the app directory. Place the built jar there and add the following line once under [JavaOptions] in BitChord.cfg.

~~~
java-options=-javaagent:$APPDIR\JunkiQueue300.jar
~~~

Restart BitChord, play a queue, and enable Continue Playing (Beta) in JunkiNotch under Music and lyrics. To undo, quit BitChord and restore the previous configuration and jar, removing the added jar if there was none before.
