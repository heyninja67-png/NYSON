package dev.nyson.studio

import android.content.Context
import android.net.Uri
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Add
import androidx.compose.material.icons.filled.FolderOpen
import androidx.compose.material.icons.filled.Save
import androidx.compose.material.icons.filled.Code
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import java.io.File

private val Bg = Color(0xFF090D16)
private val Panel = Color(0xFF111827)
private val PanelAlt = Color(0xFF172235)
private val Accent = Color(0xFF7C9CFF)
private val Muted = Color(0xFF8492A8)
private val Ink = Color(0xFFE8EEFA)

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        StudioContext.context = applicationContext
        val projectDir = File(filesDir, "Projects").apply { mkdirs() }
        setContent {
            MaterialTheme(colorScheme = darkColorScheme(
                background = Bg, surface = Panel, primary = Accent,
                onBackground = Ink, onSurface = Ink
            )) { StudioScreen(projectDir) }
        }
    }
}

private object StudioContext { lateinit var context: Context }

@Composable
private fun StudioScreen(projectDir: File) {
    val projectFiles = remember { mutableStateListOf<File>() }
    var activeFile by remember { mutableStateOf<File?>(null) }
    var activeUri by remember { mutableStateOf<Uri?>(null) }
    var fileName by remember { mutableStateOf("welcome.nys") }
    var code by remember { mutableStateOf("world HelloNyson {\n    state greeting: Text = \"Olá, Nyson!\"\n}\n") }
    var dirty by remember { mutableStateOf(false) }
    var status by remember { mutableStateOf("Pronto para editar") }

    fun refresh() {
        projectFiles.clear()
        projectFiles.addAll(projectDir.listFiles()?.filter { it.isFile && it.extension == "nys" }?.sortedBy { it.name } ?: emptyList())
    }
    fun saveLocal() {
        try {
            val safe = fileName.trim().ifBlank { "sem-nome.nys" }
                .let { if (it.endsWith(".nys")) it else "$it.nys" }
                .replace(Regex("[^A-Za-z0-9._-]"), "_")
            val target = activeFile ?: File(projectDir, safe)
            target.writeText(code, Charsets.UTF_8)
            activeFile = target
            activeUri = null
            fileName = target.name
            dirty = false
            refresh()
            status = "Salvo em Projetos/${target.name}"
        } catch (e: Exception) { status = "Erro ao salvar: ${e.message ?: "falha de gravação"}" }
    }

    val openDoc = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) try {
            code = StudioContext.context.contentResolver.openInputStream(uri)?.bufferedReader(Charsets.UTF_8)?.use { it.readText() } ?: ""
            fileName = uri.lastPathSegment?.substringAfterLast('/') ?: "arquivo.nys"
            activeFile = null
            activeUri = uri
            dirty = false
            status = "Arquivo aberto"
        } catch (e: Exception) { status = "Erro ao abrir: ${e.message ?: "falha de leitura"}" }
    }
    val saveAs = rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("text/plain")) { uri ->
        if (uri != null) try {
            StudioContext.context.contentResolver.openOutputStream(uri, "wt")?.bufferedWriter(Charsets.UTF_8)?.use { it.write(code) }
                ?: error("Não foi possível gravar")
            activeUri = uri
            activeFile = null
            dirty = false
            status = "Arquivo exportado"
        } catch (e: Exception) { status = "Erro ao exportar: ${e.message ?: "falha"}" }
    }

    LaunchedEffect(Unit) { refresh() }

    Column(Modifier.fillMaxSize().background(Bg)) {
        Row(
            Modifier.fillMaxWidth().background(Panel).padding(horizontal = 14.dp, vertical = 12.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Surface(color = Accent.copy(alpha = .16f), shape = RoundedCornerShape(12.dp)) {
                Icon(Icons.Default.Code, null, tint = Accent, modifier = Modifier.padding(10.dp))
            }
            Spacer(Modifier.width(10.dp))
            Column(Modifier.weight(1f)) {
                Text("NYSON STUDIO", color = Ink, fontSize = 16.sp)
                Text("Android IDE · 0.1.0", color = Muted, fontSize = 11.sp)
            }
            Text(if (dirty) "●" else "●", color = if (dirty) Accent else Color(0xFF4CCB98))
        }
        Row(
            Modifier.fillMaxWidth().background(PanelAlt).horizontalScroll(rememberScrollState()).padding(8.dp),
            horizontalArrangement = Arrangement.spacedBy(7.dp)
        ) {
            ActionButton("Novo", Icons.Default.Add) {
                fileName = "novo-arquivo.nys"; code = ""; activeFile = null; activeUri = null
                dirty = true; status = "Novo arquivo"
            }
            ActionButton("Abrir", Icons.Default.FolderOpen) { openDoc.launch(arrayOf("text/*", "application/octet-stream")) }
            ActionButton("Salvar", Icons.Default.Save) {
                val uri = activeUri
                if (uri == null) saveLocal() else try {
                    StudioContext.context.contentResolver.openOutputStream(uri, "wt")?.bufferedWriter(Charsets.UTF_8)?.use { it.write(code) }
                        ?: error("Não foi possível gravar")
                    dirty = false; status = "Arquivo salvo"
                } catch (e: Exception) { status = "Erro ao salvar: ${e.message ?: "falha"}" }
            }
            Button(onClick = { saveAs.launch(fileName) }) { Text("Exportar") }
        }
        Row(Modifier.weight(1f).fillMaxWidth()) {
            Column(Modifier.width(116.dp).fillMaxHeight().background(Panel).padding(8.dp)) {
                Text("PROJETO", color = Muted, fontSize = 10.sp)
                Spacer(Modifier.height(9.dp))
                Text("Nyson", color = Ink, fontSize = 13.sp)
                Spacer(Modifier.height(7.dp))
                projectFiles.forEach { file ->
                    Text(
                        "◇  ${file.name}",
                        color = if (activeFile == file) Accent else Muted,
                        fontSize = 11.sp,
                        modifier = Modifier.fillMaxWidth().clickable {
                            try {
                                code = file.readText(Charsets.UTF_8); fileName = file.name
                                activeFile = file; activeUri = null; dirty = false
                                status = "Aberto: ${file.name}"
                            } catch (_: Exception) { status = "Não foi possível abrir o arquivo" }
                        }.padding(vertical = 7.dp)
                    )
                }
            }
            Box(Modifier.width(1.dp).fillMaxHeight().background(Color(0xFF26334A)))
            Column(Modifier.weight(1f).fillMaxHeight()) {
                Row(
                    Modifier.fillMaxWidth().background(Panel).padding(horizontal = 12.dp, vertical = 10.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text(fileName + if (dirty) "  •" else "", color = Ink, fontSize = 12.sp)
                    Spacer(Modifier.weight(1f))
                    Text("NYSON", color = Accent, fontSize = 10.sp)
                }
                Row(Modifier.weight(1f).fillMaxWidth().padding(top = 8.dp, end = 8.dp)) {
                    val lineCount = code.count { it == '\n' } + 1
                    Column(
                        Modifier.width(34.dp).verticalScroll(rememberScrollState()).padding(top = 3.dp),
                        horizontalAlignment = Alignment.End
                    ) {
                        repeat(lineCount) { i ->
                            Text(
                                "${i + 1}", color = Muted.copy(alpha = .75f),
                                fontFamily = FontFamily.Monospace, fontSize = 12.sp,
                                modifier = Modifier.padding(end = 8.dp, bottom = 5.dp)
                            )
                        }
                    }
                    BasicTextField(
                        value = code,
                        onValueChange = { code = it; dirty = true; status = "Alterações não salvas" },
                        modifier = Modifier.weight(1f).fillMaxHeight()
                            .verticalScroll(rememberScrollState()).horizontalScroll(rememberScrollState())
                            .padding(start = 4.dp, top = 2.dp),
                        textStyle = TextStyle(
                            color = Ink, fontFamily = FontFamily.Monospace,
                            fontSize = 13.sp, lineHeight = 21.sp
                        ),
                        cursorBrush = SolidColor(Accent)
                    )
                }
                Text(
                    "Runtime Nyson Android ainda não integrado",
                    color = Muted, fontSize = 10.sp,
                    modifier = Modifier.fillMaxWidth().background(Panel).padding(10.dp)
                )
            }
        }
        Row(
            Modifier.fillMaxWidth().background(Panel).padding(horizontal = 12.dp, vertical = 8.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Text(status, color = Muted, fontSize = 10.sp, modifier = Modifier.weight(1f))
            Text("UTF-8 · .nys", color = Accent, fontSize = 10.sp)
        }
    }
}

@Composable
private fun ActionButton(label: String, icon: ImageVector, onClick: () -> Unit) {
    Button(onClick = onClick) {
        Icon(icon, contentDescription = null)
        Spacer(Modifier.width(4.dp))
        Text(label, fontSize = 12.sp)
    }
}
