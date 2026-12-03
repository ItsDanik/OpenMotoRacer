package org.openmotoracer.app;

import org.libsdl.app.SDLActivity;

public class GameActivity extends SDLActivity {
    @Override
    protected String[] getArguments() {
        java.io.File conf = new java.io.File(getExternalFilesDir(null), "conf");
        conf.mkdirs();
        return new String[] { "-data", LauncherActivity.dataDir(this).getPath(),
                              "-home", conf.getPath(), "-fullscreen" };
    }

    // the game's C globals do not start over: its process (":game") ends with the activity
    @Override
    protected void onDestroy() {
        super.onDestroy();
        System.exit(0);
    }
}
