package com.samtupy.nvgt;
import org.libsdl.app.SDLActivity;
public class NVGTGame extends SDLActivity {
	protected String getMainSharedObject() {
		return getContext().getApplicationInfo().nativeLibraryDir + "/libgame.so";
	}
	protected String[] getLibraries() {
		return new String[] {"SDL3", "game"};
	}
	@Override
	protected void onDestroy() {
		DialogUtils.closeAll(); // First, as SDL waits for the game to end.
		super.onDestroy();
	}
}
