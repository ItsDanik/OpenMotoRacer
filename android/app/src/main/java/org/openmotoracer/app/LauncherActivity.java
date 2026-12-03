package org.openmotoracer.app;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/** Starts the game if its files are here; otherwise copies them from a folder the player picks. */
public class LauncherActivity extends Activity {
    private TextView text;
    private Button button;

    static File dataDir(Context c) {
        File dir = new File(c.getExternalFilesDir(null), "gamedata");
        dir.mkdirs();
        return dir;
    }

    private static boolean hasGame(File dir) {
        String[] names = dir.list();
        boolean exe = false, data = false;
        if (names != null)
            for (String n : names) {
                exe |= n.equalsIgnoreCase("game.exe");
                data |= n.equalsIgnoreCase("data");
            }
        return exe && data;
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (hasGame(dataDir(this))) {
            play();
            return;
        }
        text = new TextView(this);
        text.setText("OpenMotoRacer needs your own copy of Moto Racer (GOG).\n"
                + "Copy the installed game folder (game.EXE, data, 02.wav-13.wav) to this device,\n"
                + "then pick that folder.");
        text.setGravity(Gravity.CENTER);
        button = new Button(this);
        button.setText("Pick game folder");
        button.setOnClickListener(v -> startActivityForResult(
                new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), 1));
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        box.addView(text);
        box.addView(button, new LinearLayout.LayoutParams(-2, -2));
        setContentView(box);
    }

    private void play() {
        startActivity(new Intent(this, GameActivity.class));
        finish();
    }

    @Override
    protected void onActivityResult(int request, int result, Intent picked) {
        if (result != RESULT_OK || picked == null)
            return;
        Uri tree = picked.getData();
        button.setEnabled(false);
        text.setText("Copying...");
        new Thread(() -> {
            String error = null;
            try {
                // copied aside and renamed when whole: an interrupted copy is not taken for the game
                File to = dataDir(this), part = new File(to.getPath() + ".part");
                delete(part);
                part.mkdirs();
                copy(tree, DocumentsContract.getTreeDocumentId(tree), part);
                if (hasGame(part)) {
                    delete(to);
                    if (!part.renameTo(to))
                        throw new IOException("cannot rename " + part);
                }
            } catch (Exception e) {
                error = e.toString();
            }
            String failed = error;
            runOnUiThread(() -> {
                if (failed == null && hasGame(dataDir(this))) {
                    play();
                    return;
                }
                text.setText(failed != null ? "Copy failed: " + failed
                        : "No game.EXE and data folder there. Pick the Moto Racer folder.");
                button.setEnabled(true);
            });
        }).start();
    }

    private static void delete(File f) {
        File[] inside = f.listFiles();
        if (inside != null)
            for (File g : inside)
                delete(g);
        f.delete();
    }

    private void copy(Uri tree, String id, File to) throws IOException {
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, id);
        String[] columns = { Document.COLUMN_DOCUMENT_ID, Document.COLUMN_DISPLAY_NAME,
                             Document.COLUMN_MIME_TYPE };
        try (Cursor c = getContentResolver().query(children, columns, null, null, null)) {
            while (c != null && c.moveToNext()) {
                String name = c.getString(1);
                if (name.contains("/") || name.equals("..") || name.equals("."))
                    continue;
                File out = new File(to, name);
                if (Document.MIME_TYPE_DIR.equals(c.getString(2))) {
                    out.mkdirs();
                    copy(tree, c.getString(0), out);
                    continue;
                }
                Uri file = DocumentsContract.buildDocumentUriUsingTree(tree, c.getString(0));
                try (InputStream in = getContentResolver().openInputStream(file);
                     OutputStream os = new java.io.FileOutputStream(out)) {
                    byte[] buf = new byte[1 << 16];
                    for (int n; (n = in.read(buf)) > 0; )
                        os.write(buf, 0, n);
                }
            }
        }
    }
}
