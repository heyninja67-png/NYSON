package org.nyson.studio;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import androidx.documentfile.provider.DocumentFile;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.InputStream;
import java.io.ByteArrayOutputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

/** Thin Android SAF bridge. Project/editor behavior remains in Nyson. */
public final class NysonSafBridgeActivity extends Activity {
    private static final int REQUEST_TREE = 7401;
    private static Uri currentTreeUri;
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
            currentTreeUri = uri;
            selected = uri.toString();
        }
        nativeDirectorySelected(selected, callback == null ? "" : callback);
        finish();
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

    private static Uri resolveFile(Activity owner, String path, boolean create) throws Exception {
        if (currentTreeUri != null && path.startsWith(currentTreeUri.toString() + "/")) {
            String relative = path.substring(currentTreeUri.toString().length() + 1);
            DocumentFile current = DocumentFile.fromTreeUri(owner, currentTreeUri);
            if (current == null) throw new IllegalStateException("Pasta do projeto indisponível");
            String[] parts = relative.split("/");
            for (int i = 0; i < parts.length; i++) {
                if (parts[i].isEmpty()) continue;
                DocumentFile child = current.findFile(parts[i]);
                if (child == null && create) {
                    child = i == parts.length - 1
                            ? current.createFile("text/plain", parts[i])
                            : current.createDirectory(parts[i]);
                }
                if (child == null) throw new IllegalStateException("Arquivo não encontrado: " + parts[i]);
                current = child;
            }
            return current.getUri();
        }
        return Uri.parse(path);
    }

    public static String readFile(Activity owner, String path) {
        String contents = "";
        boolean success = false;
        try {
            Uri target = resolveFile(owner, path, false);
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
            Uri target = resolveFile(owner, path, true);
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
