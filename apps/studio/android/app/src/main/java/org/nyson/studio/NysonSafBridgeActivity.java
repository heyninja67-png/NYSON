package org.nyson.studio;

import android.app.Activity;
import android.content.Intent;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.net.Uri;
import android.os.Bundle;
import android.os.Looper;
import androidx.documentfile.provider.DocumentFile;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.InputStream;
import java.io.ByteArrayOutputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;

/** Thin Android SAF bridge. Project/editor behavior remains in Nyson. */
public final class NysonSafBridgeActivity extends Activity {
    private static final int REQUEST_TREE = 7401;
    private static native void nativeDirectorySelected(String uri, String callback);

    public static void launchPicker(Activity owner, String callback) {
        owner.runOnUiThread(() -> {
            Intent intent = new Intent(owner, NysonSafBridgeActivity.class);
            intent.putExtra("callback", callback);
            owner.startActivity(intent);
        });
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        Intent picker = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        picker.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION
                | Intent.FLAG_GRANT_WRITE_URI_PERMISSION
                | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        startActivityForResult(picker, REQUEST_TREE);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != REQUEST_TREE) return;
        String callback = getIntent().getStringExtra("callback");
        String selected = "";
        if (result == RESULT_OK && data != null && data.getData() != null) {
            Uri uri = data.getData();
            int flags = data.getFlags() & (Intent.FLAG_GRANT_READ_URI_PERMISSION
                    | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
            try { getContentResolver().takePersistableUriPermission(uri, flags); }
            catch (SecurityException ignored) {}
            selected = uri.toString();
        }
        nativeDirectorySelected(selected, callback == null ? "" : callback);
        finish();
    }

    /** Android clipboard access is exposed as a primitive; editing decisions stay in Nyson. */
    private static String readClipboardOnUiThread(Activity owner) {
        try {
            ClipboardManager clipboard = (ClipboardManager) owner.getSystemService(Context.CLIPBOARD_SERVICE);
            if (clipboard == null || !clipboard.hasPrimaryClip()) return "";
            ClipData clip = clipboard.getPrimaryClip();
            if (clip == null || clip.getItemCount() == 0) return "";
            CharSequence value = clip.getItemAt(0).coerceToText(owner);
            return value == null ? "" : value.toString();
        } catch (Exception ignored) {
            return "";
        }
    }

    public static String readClipboard(Activity owner) {
        if (Looper.myLooper() == Looper.getMainLooper()) return readClipboardOnUiThread(owner);
        AtomicReference<String> result = new AtomicReference<>("");
        CountDownLatch latch = new CountDownLatch(1);
        owner.runOnUiThread(() -> {
            result.set(readClipboardOnUiThread(owner));
            latch.countDown();
        });
        try { latch.await(2, TimeUnit.SECONDS); }
        catch (InterruptedException interrupted) { Thread.currentThread().interrupt(); }
        return result.get();
    }

    public static void writeClipboard(Activity owner, String contents) {
        Runnable write = () -> {
            try {
                ClipboardManager clipboard = (ClipboardManager) owner.getSystemService(Context.CLIPBOARD_SERVICE);
                if (clipboard != null) {
                    clipboard.setPrimaryClip(ClipData.newPlainText("Nyson", contents == null ? "" : contents));
                }
            } catch (Exception ignored) {}
        };
        if (Looper.myLooper() == Looper.getMainLooper()) write.run();
        else {
            CountDownLatch latch = new CountDownLatch(1);
            owner.runOnUiThread(() -> {
                write.run();
                latch.countDown();
            });
            try { latch.await(2, TimeUnit.SECONDS); }
            catch (InterruptedException interrupted) { Thread.currentThread().interrupt(); }
        }
    }

    public static String listDirectory(Activity owner, String path) {
        try {
            DocumentFile tree = DocumentFile.fromTreeUri(owner, Uri.parse(path));
            JSONArray files = new JSONArray();
            if (tree != null) {
                for (DocumentFile file : tree.listFiles()) {
                    if (!file.isDirectory()) {
                        files.put(new JSONObject()
                                .put("name", file.getName() == null ? "arquivo" : file.getName())
                                .put("path", file.getUri().toString())
                                .put("directory", false));
                    }
                }
            }
            return new JSONObject().put("path", path).put("files", files).toString();
        } catch (Exception error) {
            try { return new JSONObject().put("path", path).put("files", new JSONArray()).toString(); }
            catch (Exception ignored) { return "{\"path\":\"\",\"files\":[]}"; }
        }
    }

    public static String createFile(Activity owner, String parentUri, String name) {
        String path = "";
        boolean success = false;
        try {
            DocumentFile parent = DocumentFile.fromTreeUri(owner, Uri.parse(parentUri));
            DocumentFile created = parent == null ? null : parent.createFile("text/plain", name);
            if (created != null) {
                path = created.getUri().toString();
                success = true;
            }
        } catch (Exception ignored) {}
        try {
            return new JSONObject().put("path", path).put("success", success).toString();
        } catch (Exception ignored) { return "{\"path\":\"\",\"success\":false}"; }
    }

    public static String readFile(Activity owner, String path) {
        String contents = "";
        boolean success = false;
        try {
            Uri target = Uri.parse(path);
            try (InputStream in = owner.getContentResolver().openInputStream(target)) {
                if (in != null) {
                    ByteArrayOutputStream bytes = new ByteArrayOutputStream();
                    byte[] buffer = new byte[8192];
                    int count;
                    while ((count = in.read(buffer)) >= 0) bytes.write(buffer, 0, count);
                    contents = new String(bytes.toByteArray(), StandardCharsets.UTF_8);
                    success = true;
                }
            }
        } catch (Exception ignored) {}
        try {
            return new JSONObject().put("path", path).put("contents", contents).put("success", success).toString();
        } catch (Exception ignored) { return "{\"path\":\"\",\"contents\":\"\",\"success\":false}"; }
    }

    public static String writeFile(Activity owner, String path, String contents) {
        boolean success = false;
        try {
            Uri target = Uri.parse(path);
            try (OutputStream out = owner.getContentResolver().openOutputStream(target, "wt")) {
                if (out != null) {
                    out.write(contents.getBytes(StandardCharsets.UTF_8));
                    success = true;
                }
            }
        } catch (Exception ignored) {}
        try {
            return new JSONObject().put("path", path).put("contents", contents).put("success", success).toString();
        } catch (Exception ignored) { return "{\"path\":\"\",\"contents\":\"\",\"success\":false}"; }
    }
}
