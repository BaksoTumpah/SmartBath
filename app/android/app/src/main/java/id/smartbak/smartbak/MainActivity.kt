package id.smartbak.smartbak

import android.annotation.SuppressLint
import android.app.Activity
import android.app.AlertDialog
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Intent
import android.content.pm.PackageInstaller
import android.media.AudioAttributes
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.provider.Settings
import android.text.InputType
import android.view.ViewGroup
import android.view.WindowInsets
import android.webkit.*
import android.widget.*
import com.google.firebase.messaging.FirebaseMessaging
import java.net.HttpURLConnection
import java.net.URL

private const val RILIS = "https://github.com/BaksoTumpah/SmartBath/releases/latest/download/"
private const val IP_BAWAAN = "bathtub.local"
private const val ONLINE_BAWAAN = "https://smartbath.abantuan35.workers.dev"
private const val PILIH_BERKAS = 1

class MainActivity : Activity() {
    private lateinit var web: WebView
    // nama berkas dan kunci sama dengan aplikasi lama, supaya alamat yang sudah diisi tetap terpakai
    private val simpan by lazy { getSharedPreferences("FlutterSharedPreferences", MODE_PRIVATE) }
    private val ip get() = simpan.getString("flutter.ip", null)?.trim()?.removePrefix("http://")?.trimEnd('/')?.ifEmpty { null } ?: IP_BAWAAN
    private val online: String get() {
        val a = simpan.getString("flutter.online", null)?.trim()?.trimEnd('/').orEmpty()
        return if (a.isEmpty()) ONLINE_BAWAAN else if (a.startsWith("http")) a else "https://$a"
    }
    @Volatile private var alamatLokal = ""
    @Volatile private var alamatOnline = ""
    private var modeOnline = false
    private var berkas: ValueCallback<Array<Uri>>? = null
    private var dialog: AlertDialog? = null
    @Volatile private var sibuk = false

    override fun onCreate(b: Bundle?) {
        super.onCreate(b)
        channel()
        pasangWeb()
        notifikasi()
        buka(b?.getBoolean("online") ?: simpan.getBoolean("flutter.mode", false), ingat = false)
    }

    override fun onSaveInstanceState(out: Bundle) {
        super.onSaveInstanceState(out)
        out.putBoolean("online", modeOnline)
    }

    @SuppressLint("SetJavaScriptEnabled")
    private fun pasangWeb() {
        val akar = FrameLayout(this)
        web = WebView(this)
        akar.addView(web, ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT)
        if (Build.VERSION.SDK_INT >= 30) akar.setOnApplyWindowInsetsListener { v, w ->
            val i = w.getInsets(WindowInsets.Type.systemBars() or WindowInsets.Type.displayCutout() or WindowInsets.Type.ime())
            v.setPadding(i.left, i.top, i.right, i.bottom)
            WindowInsets.CONSUMED
        }
        setContentView(akar)
        web.setBackgroundColor(getColor(R.color.latar))
        // debugger hanya di Android non-ritel (emulator uji); HP biasa bertipe "user"
        if (Build.TYPE != "user") WebView.setWebContentsDebuggingEnabled(true)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.addJavascriptInterface(Jembatan(), "App")
        val skrip = assets.open("app.js").bufferedReader().readText()
        web.webViewClient = object : WebViewClient() {
            // Halaman diambil dari dalam APK, tetapi alamatnya tetap alamat alat/server,
            // sehingga permintaan data (/api dan WebSocket) berjalan seperti biasa.
            override fun shouldInterceptRequest(v: WebView, r: WebResourceRequest): WebResourceResponse? {
                if (!r.isForMainFrame || r.method != "GET") return null
                val u = r.url
                if (u.path.orEmpty() !in listOf("", "/")) return null
                // 192.168.4.1 = portal setup Wi-Fi milik alat, biarkan dari alat
                val nama = when {
                    u.host == "192.168.4.1" -> return null
                    sama(u, alamatLokal) -> "lokal.html"
                    sama(u, alamatOnline) -> "online.html"
                    else -> return null
                }
                return WebResourceResponse("text/html", "utf-8", 200, "OK", mapOf("Cache-Control" to "no-store"), assets.open(nama))
            }
            override fun shouldOverrideUrlLoading(v: WebView, r: WebResourceRequest): Boolean {
                if (sama(r.url, alamatLokal) || sama(r.url, alamatOnline)) return false
                luar(r.url.toString())   // situs lain dibuka di browser, tidak di dalam aplikasi
                return true
            }
            override fun onPageFinished(v: WebView, url: String) { v.evaluateJavascript(skrip, null) }
            override fun onRenderProcessGone(v: WebView, d: RenderProcessGoneDetail): Boolean {
                (v.parent as? ViewGroup)?.removeView(v)
                v.destroy()
                recreate()
                return true
            }
        }
        web.webChromeClient = object : WebChromeClient() {
            // tombol pilih file (upload firmware manual)
            override fun onShowFileChooser(v: WebView, cb: ValueCallback<Array<Uri>>, p: FileChooserParams): Boolean {
                berkas?.onReceiveValue(null)
                berkas = cb
                return try { startActivityForResult(p.createIntent(), PILIH_BERKAS); true }
                catch (e: Exception) { berkas = null; false }
            }
        }
    }

    override fun onActivityResult(req: Int, res: Int, data: Intent?) {
        super.onActivityResult(req, res, data)
        if (req != PILIH_BERKAS) return
        berkas?.onReceiveValue(WebChromeClient.FileChooserParams.parseResult(res, data))
        berkas = null
    }

    private fun sama(u: Uri, alamat: String): Boolean {
        val a = Uri.parse(alamat)
        return a.host != null && u.scheme.equals(a.scheme, true) && u.host.equals(a.host, true) && u.port == a.port
    }

    private fun buka(keOnline: Boolean, ingat: Boolean) {
        modeOnline = keOnline
        if (ingat) simpan.edit().putBoolean("flutter.mode", keOnline).apply()
        alamatLokal = "http://$ip/"
        alamatOnline = "$online/"
        web.loadUrl(if (keOnline) alamatOnline else alamatLokal)
    }

    // dipanggil halaman lewat App.postMessage(...)
    inner class Jembatan {
        @JavascriptInterface
        fun postMessage(m: String) = runOnUiThread {
            if (isFinishing || isDestroyed) return@runOnUiThread
            when (m) {
                "alamat" -> alamat()
                "update" -> update()
                "lokal" -> buka(false, ingat = true)
                "online" -> buka(true, ingat = true)
                // alat tidak terjangkau: pindah ke online tanpa mengubah tab yang diingat
                "jauh" -> if (!modeOnline) { pesan("Alat di luar jangkauan, pindah ke Online"); buka(true, ingat = false) }
            }
        }
    }

    private fun alamat() {
        if (dialog?.isShowing == true) return
        val jarak = (20 * resources.displayMetrics.density).toInt()
        val kolom = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(jarak, jarak / 2, jarak, 0) }
        fun isian(judul: String, nilai: String): EditText {
            kolom.addView(TextView(this).apply { text = judul })
            return EditText(this).apply {
                setText(nilai); setSingleLine()
                inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_URI
                kolom.addView(this)
            }
        }
        val a = isian("IP lokal (Wi-Fi rumah)", ip)
        val o = isian("Alamat server online", online)
        fun tombol(judul: String, aksi: () -> Unit) = kolom.addView(Button(this).apply { text = judul; isAllCaps = false; setOnClickListener { aksi() } })
        tombol("Atur suara notifikasi") { suara() }
        tombol("Update firmware di browser") { luar("http://$ip/#pengaturan") }
        dialog = AlertDialog.Builder(this).setTitle("Alamat alat")
            .setView(ScrollView(this).apply { addView(kolom) })
            .setNegativeButton("Batal", null)
            .setPositiveButton("Sambungkan") { _, _ ->
                simpan.edit().putString("flutter.ip", a.text.toString().trim()).putString("flutter.online", o.text.toString().trim()).apply()
                buka(simpan.getBoolean("flutter.mode", false), ingat = false)
            }.show()
    }

    @Deprecated("Deprecated in Java")
    @SuppressLint("MissingSuperCall")
    override fun onBackPressed() {
        // dari Pengaturan/Notifikasi kembali ke beranda dulu
        // tanyakan ke halaman sendiri: true berarti sedang di halaman dalam dan sudah dikembalikan
        web.evaluateJavascript("(function(){if(location.hash.length<2)return false;location.hash='';return true})()") {
            if (it != "true") finish()
        }
    }

    private fun pesan(t: String) = Toast.makeText(this, t, Toast.LENGTH_LONG).show()

    private fun luar(u: String) {
        try { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(u))) } catch (e: Exception) { pesan("Tidak ada aplikasi untuk membuka tautan") }
    }

    private fun channel() {
        if (Build.VERSION.SDK_INT < 26) return
        val nm = getSystemService(NotificationManager::class.java)
        nm.deleteNotificationChannel("bak_alarm")
        val ch = NotificationChannel("bak_alarm2", "Alarm bak", NotificationManager.IMPORTANCE_HIGH)
        ch.setSound(Uri.parse("android.resource://$packageName/raw/alarm"),
            AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_NOTIFICATION).build())
        nm.createNotificationChannel(ch)
        nm.createNotificationChannel(NotificationChannel("bak_info", "Info bak", NotificationManager.IMPORTANCE_DEFAULT))
    }

    private fun notifikasi() {
        if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0)
            requestPermissions(arrayOf("android.permission.POST_NOTIFICATIONS"), 2)
        try {
            FirebaseMessaging.getInstance().subscribeToTopic("bak").addOnCompleteListener {
                android.util.Log.i("SmartBath", "langganan notifikasi: " + it.isSuccessful + " " + (it.exception?.message ?: ""))
                if (!isDestroyed) pesan(if (it.isSuccessful) "Notifikasi aktif" else "Notifikasi gagal, buka ulang dengan internet aktif")
            }
        } catch (e: Exception) { pesan("Notifikasi gagal: " + e.message) }
    }

    private fun suara() {
        val i = if (Build.VERSION.SDK_INT >= 26)
            Intent(Settings.ACTION_CHANNEL_NOTIFICATION_SETTINGS).putExtra(Settings.EXTRA_CHANNEL_ID, "bak_alarm2")
                .putExtra(Settings.EXTRA_APP_PACKAGE, packageName)
        else Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:$packageName"))
        try { startActivity(i) } catch (e: Exception) { pesan("Buka Pengaturan HP, pilih Notifikasi SmartBath") }
    }

    // ---- update aplikasi dari GitHub ----
    private fun unduh(u: String): HttpURLConnection {
        val c = URL(u).openConnection() as HttpURLConnection
        c.connectTimeout = 15000; c.readTimeout = 30000
        if (c.responseCode != 200) throw Exception("server menjawab " + c.responseCode)
        return c
    }
    private fun versi(v: String): Int {
        val p = v.trim().split(".")
        return (p[0].toIntOrNull() ?: 0) * 1000 + (p.getOrNull(1)?.toIntOrNull() ?: 0)
    }

    private fun update() {
        if (Build.VERSION.SDK_INT >= 26 && !packageManager.canRequestPackageInstalls()) {
            startActivity(Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:$packageName")))
            pesan("Izinkan SmartBath memasang aplikasi, lalu tekan Update sekali lagi.")
            return
        }
        if (sibuk) { pesan("Masih mengunduh…"); return }
        sibuk = true
        pesan("Memeriksa versi aplikasi…")
        Thread {
            var hasil: String
            try {
                val baru = unduh(RILIS + "version.txt").inputStream.bufferedReader().readText().trim()
                @Suppress("DEPRECATION") val kini = packageManager.getPackageInfo(packageName, 0).versionName ?: "0"
                if (versi(baru) <= versi(kini)) hasil = "Aplikasi sudah versi terbaru ($kini)."
                else {
                    val pi = packageManager.packageInstaller
                    val id = pi.createSession(PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL))
                    pi.openSession(id).use { s ->
                        s.openWrite("app.apk", 0, -1).use { out ->
                            unduh(RILIS + "SmartBath.apk").inputStream.use { it.copyTo(out) }
                            s.fsync(out)
                        }
                        val balik = Intent(this, MainActivity::class.java).setAction("sb.PASANG")
                        val flag = PendingIntent.FLAG_UPDATE_CURRENT or (if (Build.VERSION.SDK_INT >= 31) PendingIntent.FLAG_MUTABLE else 0)
                        s.commit(PendingIntent.getActivity(this, id, balik, flag).intentSender)
                    }
                    hasil = "Versi $baru terunduh, konfirmasi pemasangan."
                }
            } catch (e: Exception) { hasil = "Update aplikasi gagal: " + (e.message ?: "tidak bisa mengunduh") }
            sibuk = false
            runOnUiThread { pesan(hasil) }
        }.start()
    }

    // Jawaban pemasang Android: tampilkan dialog konfirmasi
    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        if (intent.action != "sb.PASANG") return
        val st = intent.getIntExtra(PackageInstaller.EXTRA_STATUS, -999)
        if (st == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            @Suppress("DEPRECATION") val tanya = intent.getParcelableExtra<Intent>(Intent.EXTRA_INTENT)
            if (tanya != null) startActivity(tanya)
        } else if (st != PackageInstaller.STATUS_SUCCESS) {
            pesan("Pemasangan batal atau gagal: " + intent.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE))
        }
    }
}
