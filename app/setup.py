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
t = m.read_text().replace('android:label="smartbak"', 'android:label="SmartBath"').replace('<application', '<uses-permission android:name="android.permission.INTERNET"/>\n<uses-permission android:name="android.permission.POST_NOTIFICATIONS"/>\n<application android:usesCleartextTraffic="true"', 1)
t = t.replace('</application>', '<meta-data android:name="com.google.firebase.messaging.default_notification_channel_id" android:value="bak_alarm2"/>\n</application>')
m.write_text(t)
next(root.rglob('MainActivity.kt')).write_text('''package id.smartbak.smartbak
import android.app.*
import android.media.AudioAttributes
import android.net.Uri
import android.os.*
import android.content.Intent
import android.provider.Settings
import io.flutter.embedding.android.FlutterActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.MethodChannel

class MainActivity : FlutterActivity() {
    override fun configureFlutterEngine(engine: FlutterEngine) {
        super.configureFlutterEngine(engine)
        MethodChannel(engine.dartExecutor.binaryMessenger, "sb").setMethodCallHandler { call, result ->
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
