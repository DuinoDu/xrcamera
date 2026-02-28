.PHONY: build install uninstall run stop

ADB="adb"

apk=./android/build/build/outputs/apk/standard/debug/android_debug.apk
# Find package name by "adb shell pm list packages | grep -i hello"
package=com.godotopenxrvendors.xrcameraviewer
# Find activity name by "adb shell dumpsys package {package-name} | grep -i activity"
activity="com.godot.game.GodotApp"

build-plugin:
	cd ../.. && make build
build:
	godot --headless --path . --export-debug Android
	# godot --headless --path . --quit
install:
	$(ADB) install -r -d $(apk)
build-install: build install
	echo "Done"
build-install2: build-plugin build install
	echo "Done"
uninstall:
	$(ADB) uninstall $(package)
run:
	$(ADB) shell am start -n $(package)/$(activity)
	logcat -p $(package)
	make stop
stop: 
	$(ADB) shell am force-stop $(package)

log:
	$(ADB) logcat -c | $(ADB) logcat | grep -e "godot"
log999:
	$(ADB) logcat -c && $(ADB) logcat 2>&1 | tee android.log
crash:
	adb logcat -d > crash.log
clean:
	./gradlew clean
