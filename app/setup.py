import json, shutil, pathlib
from PIL import Image
root = pathlib.Path('build_app/android/app/src/main')
g = json.load(open('app/google-services.json'))
c = g['client'][0]
vals = {'google_app_id': c['client_info']['mobilesdk_app_id'], 'google_api_key': c['api_key'][0]['current_key'],
        'gcm_defaultSenderId': g['project_info']['project_number'], 'project_id': g['project_info']['project_id']}
(root/'res/values/firebase.xml').write_text('<resources>' + ''.join(f'<string name="{k}" translatable="false">{v}</string>' for k, v in vals.items()) + '</resources>')
(root/'res/raw').mkdir(exist_ok=True); shutil.copy('app/alarm.wav', root/'res/raw/alarm.wav')
(root/'res/raw/keep.xml').write_text('<resources xmlns:tools="http://schemas.android.com/tools" tools:keep="@raw/alarm"/>')  # cegah file suara dihapus saat penyusutan
for d, px in {'mdpi':48,'hdpi':72,'xhdpi':96,'xxhdpi':144,'xxxhdpi':192}.items():
    Image.open('app/icon.png').convert('RGBA').resize((px, px)).save(root/f'res/mipmap-{d}/ic_launcher.png')
m = root/'AndroidManifest.xml'
t = m.read_text().replace('android:label="smartbak"', 'android:label="SmartBath"').replace('<application', '<uses-permission android:name="android.permission.INTERNET"/>\n<uses-permission android:name="android.permission.POST_NOTIFICATIONS"/>\n<uses-permission android:name="android.permission.REQUEST_INSTALL_PACKAGES"/>\n<application android:usesCleartextTraffic="true"', 1)
t = t.replace('</application>', '<meta-data android:name="com.google.firebase.messaging.default_notification_channel_id" android:value="bak_alarm2"/>\n</application>')
m.write_text(t)
# kompatibilitas HP lama: library native dikompres dan diekstrak saat pasang; x86 dibuang (tidak lengkap tanpa libflutter)
g = pathlib.Path('build_app/android/app/build.gradle.kts')
g.write_text(g.read_text() + '\nandroid { packaging { jniLibs { useLegacyPackaging = true; excludes += listOf("lib/x86/**", "lib/x86_64/**") } } }\n')
next(root.rglob('MainActivity.kt')).write_text('''package id.smartbak.smartbak
import android.app.*
import android.content.pm.PackageInstaller
import java.net.HttpURLConnection
import java.net.URL
import android.media.AudioAttributes
import android.net.Uri
import android.os.*
import android.content.Intent
import android.provider.Settings
import io.flutter.embedding.android.FlutterActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.MethodChannel

class MainActivity : FlutterActivity() {
    private val rilis = "https://github.com/BaksoTumpah/SmartBath/releases/latest/download/"
    @Volatile private var sibuk = false

    private fun buka(u: String): HttpURLConnection {
        val c = URL(u).openConnection() as HttpURLConnection
        c.connectTimeout = 15000; c.readTimeout = 30000
        if (c.responseCode != 200) throw Exception("server menjawab " + c.responseCode)
        return c
    }
    private fun versi(v: String): Int {
        val p = v.trim().split(".")
        return (p[0].toIntOrNull() ?: 0) * 1000 + (p.getOrNull(1)?.toIntOrNull() ?: 0)
    }

    private fun update(result: MethodChannel.Result) {
        if (Build.VERSION.SDK_INT >= 26 && !packageManager.canRequestPackageInstalls()) {
            startActivity(Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:$packageName")))
            result.success("Izinkan SmartBath memasang aplikasi, lalu tekan Update sekali lagi.")
            return
        }
        if (sibuk) { result.success("Masih mengunduh…"); return }
        sibuk = true
        Thread {
            var pesan = ""
            var gagal: String? = null
            try {
                val baru = buka(rilis + "version.txt").inputStream.bufferedReader().readText().trim()
                @Suppress("DEPRECATION") val kini = packageManager.getPackageInfo(packageName, 0).versionName ?: "0"
                if (versi(baru) <= versi(kini)) pesan = "Aplikasi sudah versi terbaru ($kini)."
                else {
                    val file = "SmartBath.apk"
                    val pi = packageManager.packageInstaller
                    val id = pi.createSession(PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL))
                    pi.openSession(id).use { s ->
                        s.openWrite("app.apk", 0, -1).use { out ->
                            buka(rilis + file).inputStream.use { it.copyTo(out) }
                            s.fsync(out)
                        }
                        val balik = Intent(this, MainActivity::class.java).setAction("sb.PASANG")
                        val flag = PendingIntent.FLAG_UPDATE_CURRENT or (if (Build.VERSION.SDK_INT >= 31) PendingIntent.FLAG_MUTABLE else 0)
                        s.commit(PendingIntent.getActivity(this, id, balik, flag).intentSender)
                    }
                    pesan = "Versi $baru terunduh, konfirmasi pemasangan."
                }
            } catch (e: Exception) { gagal = e.message ?: "tidak bisa mengunduh" }
            sibuk = false
            runOnUiThread { if (gagal != null) result.error("update", gagal, null) else result.success(pesan) }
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
            android.widget.Toast.makeText(this, "Pemasangan batal atau gagal: " + intent.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE), android.widget.Toast.LENGTH_LONG).show()
        }
    }

    override fun configureFlutterEngine(engine: FlutterEngine) {
        super.configureFlutterEngine(engine)
        MethodChannel(engine.dartExecutor.binaryMessenger, "sb").setMethodCallHandler { call, result ->
            if (call.method == "update") { update(result); return@setMethodCallHandler }
            if (call.method == "url") {
                startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(call.arguments as String)))
                result.success(null)
                return@setMethodCallHandler
            }
            val i = if (Build.VERSION.SDK_INT >= 26)
                Intent(Settings.ACTION_CHANNEL_NOTIFICATION_SETTINGS).putExtra(Settings.EXTRA_CHANNEL_ID, "bak_alarm2")
            else Intent(Settings.ACTION_APP_NOTIFICATION_SETTINGS)
            i.putExtra(Settings.EXTRA_APP_PACKAGE, packageName)
            startActivity(i); result.success(null)
        }
    }
    override fun onCreate(b: Bundle?) {
        super.onCreate(b)
        if (Build.VERSION.SDK_INT >= 26) {
            getSystemService(NotificationManager::class.java).deleteNotificationChannel("bak_alarm")
            val ch = NotificationChannel("bak_alarm2", "Alarm bak", NotificationManager.IMPORTANCE_HIGH)
            ch.setSound(Uri.parse("android.resource://$packageName/raw/alarm"),
                AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_NOTIFICATION).build())
            getSystemService(NotificationManager::class.java).createNotificationChannel(ch)
            getSystemService(NotificationManager::class.java).createNotificationChannel(
                NotificationChannel("bak_info", "Info bak", NotificationManager.IMPORTANCE_DEFAULT))
        }
    }
}
''')
