package org.nyson.studio

import androidx.activity.ComponentActivity
import android.content.Intent
import android.content.pm.ActivityInfo
import android.graphics.Color
import android.graphics.Typeface
import android.net.Uri
import android.os.Bundle
import android.text.Editable
import android.text.TextWatcher
import android.text.Spanned
import android.text.style.ForegroundColorSpan
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.view.inputmethod.EditorInfo
import android.widget.Button
import android.widget.EditText
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import androidx.activity.result.contract.ActivityResultContracts
import androidx.documentfile.provider.DocumentFile
import org.json.JSONArray
import org.json.JSONObject
import java.io.BufferedReader
import java.io.BufferedWriter
import java.io.File
import java.io.InputStreamReader
import java.io.OutputStreamWriter
import java.util.concurrent.Executors

private data class StudioHighlight(val line: Int, val column: Int, val length: Int, val style: String)
private data class StudioLayout(val x: Int, val y: Int, val width: Int, val height: Int)

private data class StudioNode(
    val id: String,
    val type: String,
    val parentId: String,
    val props: MutableMap<String, String> = mutableMapOf(),
    val children: MutableList<String> = mutableListOf(),
    var view: View? = null,
    var input: EditText? = null,
    var listContent: LinearLayout? = null,
    var gutter: TextView? = null,
    var suppressTextEvents: Boolean = false,
    var layout: StudioLayout? = null
)

class MainActivity : ComponentActivity() {
    private val nodes = linkedMapOf<String, StudioNode>()
    private val pendingBindings = mutableMapOf<String, String>()
    private val fileEntries = mutableListOf<Pair<String, String>>()
    private val pendingHighlights = mutableListOf<StudioHighlight>()
    private val projectTrees = mutableMapOf<String, DocumentFile>()
    private val ioExecutor = Executors.newSingleThreadExecutor()
    private val startupExecutor = Executors.newSingleThreadExecutor()
    private var rootId: String? = null
    private var runner: Process? = null
    private var runnerWriter: BufferedWriter? = null
    private var pickerCallback = ""
    private var ready = false
    private var activityResumed = false
    private var saveButton: Button? = null
    private var statusView: TextView? = null

    private val directoryPicker = registerForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri ->
        val callback = pickerCallback
        pickerCallback = ""
        if (uri != null) {
            try {
                contentResolver.takePersistableUriPermission(
                    uri,
                    Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_WRITE_URI_PERMISSION
                )
            } catch (_: Exception) {}
            DocumentFile.fromTreeUri(this, uri)?.let { tree ->
                synchronized(projectTrees) { projectTrees[uri.toString()] = tree }
            }
            sendEvent(callback, JSONObject().put("path", uri.toString()))
        } else if (callback.isNotEmpty()) {
            sendEvent(callback, JSONObject().put("path", ""))
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
        window.statusBarColor = Color.rgb(9, 13, 22)
        window.navigationBarColor = Color.rgb(9, 13, 22)
        // Asset extraction and compiler startup can take several seconds on
        // low-memory devices. Never block Android's main thread during launch.
        startupExecutor.execute {
            try {
                copyBundledRuntime()
                startNysonRunner()
            } catch (error: Exception) {
                android.util.Log.e("NysonStudio", "Falha ao preparar o runtime Nyson", error)
                runOnUiThread {
                    val message = TextView(this).apply {
                        text = "Não foi possível preparar o runtime Nyson.\n${error.message}"
                        setTextColor(Color.WHITE)
                        textSize = 16f
                        setPadding(24, 24, 24, 24)
                    }
                    setContentView(message)
                }
            }
        }
    }

    private fun copyBundledRuntime() {
        copyAssetTree("src", File(filesDir, "src"))
        copyAssetTree("apps", File(filesDir, "apps"))
        val abi = android.os.Build.SUPPORTED_ABIS.firstOrNull {
            it == "arm64-v8a" || it == "x86_64"
        } ?: throw IllegalStateException("ABI Android não suportada")
        val executable = File(filesDir, "nyson")
        assets.open("runtime/$abi/nyson").use { input ->
            executable.outputStream().use { output -> input.copyTo(output) }
        }
        executable.setExecutable(true, false)
    }

    private fun copyAssetTree(assetPath: String, destination: File) {
        val entries = assets.list(assetPath) ?: emptyArray()
        if (entries.isNotEmpty()) {
            destination.mkdirs()
            entries.forEach { name ->
                val childPath = if (assetPath.isEmpty()) name else "$assetPath/$name"
                copyAssetTree(childPath, File(destination, name))
            }
            return
        }
        try {
            destination.parentFile?.mkdirs()
            assets.open(assetPath).use { input ->
                destination.outputStream().use { output -> input.copyTo(output) }
            }
        } catch (_: Exception) {}
    }

    private fun startNysonRunner() {
        try {
            val executable = File(filesDir, "nyson")
            if (!executable.exists()) throw IllegalStateException("Runtime Nyson ARM64 ausente no APK")
            runner = ProcessBuilder(executable.absolutePath, "eval", "apps/studio/runner.nys")
                .directory(filesDir)
                .redirectErrorStream(false)
                .start()
            runnerWriter = BufferedWriter(OutputStreamWriter(runner!!.outputStream))
            Thread {
                BufferedReader(InputStreamReader(runner!!.inputStream)).useLines { lines ->
                    lines.forEach { handleProtocolLine(it) }
                }
            }.start()
            Thread {
                BufferedReader(InputStreamReader(runner!!.errorStream)).useLines { lines ->
                    lines.forEach { android.util.Log.e("NysonRuntime", it) }
                }
            }.start()
        } catch (error: Exception) {
            android.util.Log.e("NysonStudio", "Falha ao iniciar runtime", error)
            runOnUiThread {
                val message = TextView(this).apply {
                    text = "Não foi possível iniciar o runtime Nyson.\n${error.message}"
                    setTextColor(Color.WHITE)
                    textSize = 16f
                    setPadding(24, 24, 24, 24)
                }
                setContentView(message)
            }
        }
    }

    private fun handleProtocolLine(line: String) {
        val parts = line.split('\t')
        if (parts.isEmpty()) return
        when (parts[0]) {
            "NODE" -> {
                if (parts.size < 4) return
                val node = StudioNode(parts[1], parts[2], parts[3])
                runOnUiThread {
                    synchronized(nodes) {
                        if (nodes.containsKey(node.id)) return@synchronized
                        nodes[node.id] = node
                        if (node.parentId.isEmpty()) rootId = node.id
                        else nodes[node.parentId]?.children?.add(node.id)
                        createNativeView(node)
                        attachNativeView(node)
                    }
                }
            }
            "LAYOUT" -> {
                if (parts.size < 6) return
                val rect = StudioLayout(
                    parts[2].toIntOrNull() ?: return,
                    parts[3].toIntOrNull() ?: return,
                    parts[4].toIntOrNull() ?: return,
                    parts[5].toIntOrNull() ?: return
                )
                runOnUiThread {
                    synchronized(nodes) {
                        nodes[parts[1]]?.let { node -> applyNysonLayout(node, rect) }
                    }
                }
            }
            "PROP" -> {
                if (parts.size < 4) return
                val value = decodeJsonString(parts.drop(3).joinToString("\t"))
                runOnUiThread {
                    synchronized(nodes) {
                        nodes[parts[1]]?.let { node ->
                            node.props[parts[2]] = value
                            applyProperty(node, parts[2], value)
                        }
                    }
                }
            }
            "BIND" -> {
                if (parts.size < 3) return
                val value = decodeJsonString(parts.drop(2).joinToString("\t"))
                pendingBindings[parts[1]] = value
                runOnUiThread { applyBinding(parts[1], value) }
            }
            "HIGHLIGHT_BEGIN" -> synchronized(pendingHighlights) { pendingHighlights.clear() }
            "HIGHLIGHT" -> if (parts.size >= 5) {
                val span = StudioHighlight(
                    parts[1].toIntOrNull() ?: 1,
                    parts[2].toIntOrNull() ?: 1,
                    parts[3].toIntOrNull() ?: 0,
                    parts[4]
                )
                synchronized(pendingHighlights) { pendingHighlights.add(span) }
            }
            "HIGHLIGHT_END" -> runOnUiThread { applyEditorHighlights() }
            "FILES_BEGIN" -> {
                synchronized(fileEntries) { fileEntries.clear() }
                runOnUiThread { renderFileList() }
            }
            "FILE" -> {
                if (parts.size >= 3) {
                    synchronized(fileEntries) { fileEntries.add(parts[1] to parts[2]) }
                    runOnUiThread { renderFileList() }
                }
            }
            "VISIBILITY" -> {
                if (parts.size >= 3) runOnUiThread {
                    nodes[parts[1]]?.view?.visibility =
                        if (parts[2] == "true") View.VISIBLE else View.GONE
                }
            }
            "FOCUS" -> if (parts.size >= 2) runOnUiThread {
                nodes[parts[1]]?.input?.requestFocus()
            }
            "PICK_DIRECTORY" -> if (parts.size >= 2) runOnUiThread {
                pickerCallback = parts[1]
                directoryPicker.launch(null)
            }
            "FS_LIST" -> if (parts.size >= 3) ioExecutor.execute {
                listDirectory(parts[1], parts[2])
            }
            "FS_READ" -> if (parts.size >= 3) ioExecutor.execute {
                readFile(parts[1], parts[2])
            }
            "FS_WRITE" -> if (parts.size >= 4) ioExecutor.execute {
                writeFile(parts[1], decodeJsonString(parts[2]), parts[3])
            }
            "READY" -> {
                ready = true
                android.util.Log.i("NysonHost", "Studio ready")
                val metrics = resources.displayMetrics
                sendEvent(
                    "ApplicationViewportChanged",
                    JSONObject().put("width", metrics.widthPixels).put("height", metrics.heightPixels)
                )
                if (activityResumed) sendEvent("ApplicationResumed", JSONObject())
                runOnUiThread {
                    rootId?.let { nodes[it]?.view?.let { root -> setContentView(root) } }
                    pendingBindings.forEach { (key, value) -> applyBinding(key, value) }
                    renderFileList()
                }
            }
            "EFFECT" -> android.util.Log.d("NysonHost", line)
        }
    }

    private fun decodeJsonString(raw: String): String {
        return try { JSONObject("{\"value\":$raw}").optString("value", "") }
        catch (_: Exception) { raw }
    }

    private fun createNativeView(node: StudioNode) {
        val view: View = when (node.type) {
            "window", "overlay" -> FrameLayout(this)
            "column", "row" -> LinearLayout(this).apply {
                orientation = if (node.type == "row") LinearLayout.HORIZONTAL else LinearLayout.VERTICAL
                setPadding(4, 2, 4, 2)
            }
            "text" -> TextView(this).apply {
                setTextColor(Color.rgb(222, 229, 241))
                textSize = 13f
                gravity = Gravity.CENTER_VERTICAL
            }
            "button" -> Button(this).apply {
                isAllCaps = false
                textSize = 12f
                minHeight = dp(36)
                setPadding(dp(8), 0, dp(8), 0)
            }
            "input" -> EditText(this).apply {
                setSingleLine(true)
                textSize = 14f
                setTextColor(Color.WHITE)
                setHintTextColor(Color.GRAY)
                imeOptions = EditorInfo.IME_ACTION_DONE
            }
            "editor" -> createEditor(node)
            "console" -> TextView(this).apply {
                textSize = 12f
                typeface = Typeface.MONOSPACE
                setTextColor(Color.rgb(175, 190, 211))
                setPadding(dp(8), dp(6), dp(8), dp(6))
                text = "A saída do compilador aparecerá aqui."
            }
            "list" -> ScrollView(this).also { scroll ->
                val content = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
                scroll.addView(content, ViewGroup.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT
                ))
                node.listContent = content
            }
            "spacer" -> View(this)
            else -> FrameLayout(this)
        }
        node.view = view
        if (node.type == "button") {
            (view as Button).setOnClickListener {
                val action = node.props["action"] ?: return@setOnClickListener
                sendUiAction(action, "")
            }
            if (node.id == "save-file") saveButton = view
        }
        if (node.type == "input") {
            val input = view as EditText
            node.input = input
            input.addTextChangedListener(simpleWatcher { value ->
                if (!node.suppressTextEvents) node.props["onChange"]?.let { sendUiAction(it, value) }
            })
        }
        if (node.type == "list") node.props["source"]?.let { if (it == "projectFiles") renderFileList() }
    }

    private fun createEditor(node: StudioNode): View {
        val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        val gutter = TextView(this).apply {
            text = "1"
            typeface = Typeface.MONOSPACE
            textSize = 12f
            setTextColor(Color.rgb(110, 126, 151))
            setPadding(dp(8), dp(8), dp(8), dp(8))
            setBackgroundColor(Color.rgb(13, 19, 31))
            gravity = Gravity.TOP or Gravity.END
        }
        val editor = EditText(this).apply {
            typeface = Typeface.MONOSPACE
            textSize = 14f
            setTextColor(Color.rgb(226, 233, 245))
            setHintTextColor(Color.rgb(99, 112, 134))
            setBackgroundColor(Color.rgb(13, 19, 31))
            gravity = Gravity.TOP or Gravity.START
            setPadding(dp(10), dp(8), dp(10), dp(8))
            inputType = android.text.InputType.TYPE_CLASS_TEXT or
                android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE or
                android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
            imeOptions = EditorInfo.IME_FLAG_NO_EXTRACT_UI
        }
        node.gutter = gutter
        node.input = editor
        row.addView(gutter, LinearLayout.LayoutParams(dp(36), ViewGroup.LayoutParams.MATCH_PARENT))
        row.addView(editor, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1f))
        editor.addTextChangedListener(simpleWatcher { value ->
            gutter.text = (1..(value.count { it == '\n' } + 1)).joinToString("\n")
            if (!node.suppressTextEvents) sendUiAction(node.props["onChange"] ?: "editor.content-changed", value)
        })
        return row
    }

    private fun simpleWatcher(after: (String) -> Unit) = object : TextWatcher {
        override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, afterCount: Int) {}
        override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {}
        override fun afterTextChanged(s: Editable?) { after(s?.toString() ?: "") }
    }

    private fun attachNativeView(node: StudioNode) {
        val child = node.view ?: return
        if (node.parentId.isEmpty()) return
        val parentNode = nodes[node.parentId] ?: return
        val parent = if (parentNode.type == "list") parentNode.listContent else parentNode.view as? ViewGroup
        if (parent == null) return
        val params = if (parent is LinearLayout) {
            if (parent.orientation == LinearLayout.HORIZONTAL)
                LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.MATCH_PARENT)
            else LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        } else {
            ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        parent.addView(child, params)
    }

    private fun applyNysonLayout(node: StudioNode, rect: StudioLayout) {
        node.layout = rect
        android.util.Log.d("NysonLayout", "${node.id} ${rect.x},${rect.y},${rect.width},${rect.height}")
        val view = node.view ?: return
        if (node.parentId.isEmpty()) return
        val parentNode = nodes[node.parentId] ?: return
        val parent = parentNode.view as? ViewGroup ?: return
        val width = rect.width.coerceAtLeast(0)
        val height = rect.height.coerceAtLeast(0)
        if (parent is LinearLayout) {
            val params = view.layoutParams as? LinearLayout.LayoutParams
                ?: LinearLayout.LayoutParams(width, height)
            params.width = width
            params.height = height
            params.weight = 0f
            view.layoutParams = params
        } else if (parent is FrameLayout) {
            val parentRect = parentNode.layout
            val params = view.layoutParams as? FrameLayout.LayoutParams
                ?: FrameLayout.LayoutParams(width, height)
            params.width = width
            params.height = height
            params.leftMargin = rect.x - (parentRect?.x ?: 0)
            params.topMargin = rect.y - (parentRect?.y ?: 0)
            view.layoutParams = params
        }
    }

    private fun applyProperty(node: StudioNode, key: String, value: String) {
        val view = node.view ?: return
        when (key) {
            "text" -> when (view) {
                is TextView -> view.text = value
            }
            "placeholder" -> node.input?.hint = value
            "enabled" -> view.isEnabled = value != "false"
            "orientation" -> if (node.type == "window" && value == "landscape") requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
            "background" -> try { view.setBackgroundColor(Color.parseColor(value)) } catch (_: Exception) {}
            "style" -> applyTextStyle(node, value)
            "height", "width", "grow" -> updateLayoutParams(node)
            "visibleWhen" -> view.visibility = View.GONE
            "action", "onChange", "onSelect", "textBinding", "source",
            "lineNumbers", "minimap", "language", "highlighter", "onCursorChange" -> {}
        }
        if (node.type == "button" && key == "enabled" && node.id == "save-file") saveButton = view as? Button
    }

    private fun applyTextStyle(node: StudioNode, style: String) {
        val text = node.view as? TextView ?: return
        when (style) {
            "brand" -> { text.textSize = 19f; text.setTypeface(null, Typeface.BOLD); text.setTextColor(Color.WHITE) }
            "product" -> { text.textSize = 12f; text.setTextColor(Color.rgb(120, 164, 255)) }
            "panel-heading" -> { text.textSize = 11f; text.setTypeface(null, Typeface.BOLD); text.setTextColor(Color.rgb(143, 164, 195)) }
            "muted" -> { text.textSize = 11f; text.setTextColor(Color.rgb(125, 143, 169)) }
            "active-tab" -> { text.textSize = 12f; text.setTextColor(Color.WHITE) }
            "status-left", "status-right" -> { text.textSize = 10f; text.setTextColor(Color.rgb(185, 200, 220)) }
            "console-tab", "console-tab-active" -> { text.textSize = 10f; text.setPadding(dp(8), dp(4), dp(8), dp(4)) }
        }
    }

    private fun updateLayoutParams(node: StudioNode) {
        val view = node.view ?: return
        val parent = view.parent as? ViewGroup ?: return
        val width = node.props["width"]?.toIntOrNull()?.let { dp(it) }
            ?: if (parent is LinearLayout && parent.orientation == LinearLayout.VERTICAL) ViewGroup.LayoutParams.MATCH_PARENT else ViewGroup.LayoutParams.WRAP_CONTENT
        val height = node.props["height"]?.toIntOrNull()?.let { dp(it) }
            ?: if (parent is LinearLayout && parent.orientation == LinearLayout.HORIZONTAL) ViewGroup.LayoutParams.MATCH_PARENT else ViewGroup.LayoutParams.WRAP_CONTENT
        val grow = node.props["grow"] == "true" || node.type == "spacer"
        val params = view.layoutParams
        if (params is LinearLayout.LayoutParams) {
            params.width = if (grow && parent is LinearLayout && parent.orientation == LinearLayout.HORIZONTAL) 0 else width
            params.height = if (grow && parent is LinearLayout && parent.orientation == LinearLayout.VERTICAL) 0 else height
            params.weight = if (grow) 1f else 0f
            view.layoutParams = params
        } else {
            params.width = width
            params.height = height
            view.layoutParams = params
        }
    }

    private fun applyBinding(name: String, value: String) {
        nodes.values.forEach { node ->
            if (node.props["textBinding"] == name) {
                node.input?.let { input ->
                    if (input.text.toString() != value) {
                        node.suppressTextEvents = true
                        input.setText(value)
                        input.setSelection(input.text.length)
                        node.suppressTextEvents = false
                    }
                } ?: run { (node.view as? TextView)?.text = value }
            }
        }
        if (name == "dirty") saveButton?.isEnabled = value == "true"
        if (name == "status") {
            statusView = nodes.values.firstOrNull { it.props["textBinding"] == "status" }?.view as? TextView
        }
    }

    private fun renderFileList() {
        val listNode = nodes.values.firstOrNull { it.id == "project-files" } ?: return
        val container = listNode.listContent ?: return
        container.removeAllViews()
        val snapshot = synchronized(fileEntries) { fileEntries.toList() }
        snapshot.forEach { (name, path) ->
            val item = Button(this).apply {
                text = name
                isAllCaps = false
                textSize = 11f
                gravity = Gravity.START or Gravity.CENTER_VERTICAL
                setOnClickListener { sendUiAction(listNode.props["onSelect"] ?: "project.file-selected", path) }
            }
            container.addView(item, LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(36)
            ))
        }
    }

    private fun applyEditorHighlights() {
        val editor = nodes["source-editor"]?.input ?: return
        val editable = editor.text
        val source = editable.toString()
        val previous = editable.getSpans(0, editable.length, ForegroundColorSpan::class.java)
        previous.forEach { editable.removeSpan(it) }
        val spans = synchronized(pendingHighlights) { pendingHighlights.toList() }
        spans.forEach { span ->
            var line = 1
            var offset = 0
            while (line < span.line && offset < source.length) {
                if (source[offset] == '\n') line += 1
                offset += 1
            }
            val start = (offset + span.column - 1).coerceIn(0, source.length)
            val end = (start + span.length).coerceIn(start, source.length)
            if (end > start) {
                val color = when (span.style) {
                    "keyword" -> Color.rgb(126, 169, 255)
                    "control" -> Color.rgb(199, 146, 234)
                    "string" -> Color.rgb(166, 227, 161)
                    "number" -> Color.rgb(242, 192, 120)
                    "literal" -> Color.rgb(244, 184, 228)
                    "comment" -> Color.rgb(113, 128, 150)
                    "operator" -> Color.rgb(154, 170, 194)
                    else -> Color.rgb(226, 233, 245)
                }
                editable.setSpan(ForegroundColorSpan(color), start, end, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE)
            }
        }
    }

    private fun listDirectory(path: String, callback: String) {
        try {
            val tree = DocumentFile.fromTreeUri(this, Uri.parse(path))
            val files = JSONArray()
            tree?.listFiles()?.filter { !it.isDirectory }?.forEach { file ->
                files.put(JSONObject()
                    .put("name", file.name ?: "arquivo")
                    .put("path", file.uri.toString())
                    .put("directory", false))
            }
            sendEvent(callback, JSONObject().put("path", path).put("files", files))
        } catch (error: Exception) {
            android.util.Log.e("NysonFiles", "Falha ao listar diretório", error)
            sendEvent(callback, JSONObject().put("path", path).put("files", JSONArray()))
        }
    }

    private fun readFile(path: String, callback: String) {
        var contents = ""
        var success = false
        try {
            val target = resolveStudioFile(path, false)
            val stream = contentResolver.openInputStream(target)
            if (stream != null) {
                stream.bufferedReader().use { contents = it.readText() }
                success = true
            }
        } catch (error: Exception) {
            android.util.Log.e("NysonFiles", "Falha ao ler arquivo", error)
        }
        sendEvent(callback, JSONObject().put("path", path).put("contents", contents).put("success", success))
    }

    private fun resolveStudioFile(path: String, create: Boolean): Uri {
        val rootEntry = synchronized(projectTrees) {
            projectTrees.entries.firstOrNull { path.startsWith(it.key.trimEnd('/') + "/") }
        }
        if (rootEntry == null) return Uri.parse(path)
        val relativeName = path.removePrefix(rootEntry.key.trimEnd('/') + "/")
        require(relativeName.isNotBlank() && !relativeName.contains("/")) {
            "Caminho de arquivo inválido"
        }
        val directory = rootEntry.value
        val existing = directory.findFile(relativeName)
        val document = existing ?: if (create) directory.createFile("text/plain", relativeName) else null
        return document?.uri ?: throw IllegalStateException("Arquivo não encontrado: $relativeName")
    }

    private fun writeFile(path: String, contents: String, callback: String) {
        var success = false
        try {
            val target = resolveStudioFile(path, true)
            contentResolver.openOutputStream(target, "wt")?.bufferedWriter()?.use { it.write(contents) }
                ?: throw IllegalStateException("Não foi possível abrir o arquivo para escrita")
            success = true
        } catch (error: Exception) {
            android.util.Log.e("NysonFiles", "Falha ao salvar arquivo", error)
        }
        sendEvent(callback, JSONObject().put("path", path).put("contents", contents).put("success", success))
    }

    private fun sendUiAction(action: String, value: String) {
        sendEvent("StudioUiAction", JSONObject().put("action", action).put("value", value).put("number", 0))
    }

    private fun sendEvent(name: String, payload: JSONObject) {
        synchronized(this) {
            try {
                runnerWriter?.apply {
                    write("EVENT\t$name\t${payload}")
                    newLine()
                    flush()
                }
            } catch (error: Exception) {
                android.util.Log.e("NysonHost", "Falha ao enviar evento $name", error)
            }
        }
    }

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()

    override fun onResume() {
        super.onResume()
        activityResumed = true
        if (ready) sendEvent("ApplicationResumed", JSONObject())
    }

    override fun onPause() {
        if (activityResumed && ready) sendEvent("ApplicationPaused", JSONObject())
        activityResumed = false
        super.onPause()
    }

    override fun onDestroy() {
        try {
            synchronized(this) {
                runnerWriter?.write("QUIT")
                runnerWriter?.newLine()
                runnerWriter?.flush()
            }
        } catch (_: Exception) {}
        runner?.destroy()
        ioExecutor.shutdownNow()
        super.onDestroy()
    }
}
