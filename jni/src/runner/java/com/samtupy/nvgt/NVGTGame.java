package com.samtupy.nvgt;
import org.libsdl.app.SDLActivity;
public class NVGTGame extends SDLActivity {
	@Override
	protected void onDestroy() {
		DialogUtils.closeAll(); // First, as SDL waits for the game to end.
		super.onDestroy();
	}
}
