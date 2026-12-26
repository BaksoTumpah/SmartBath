package id.smartbak.smartbak

import android.os.Handler
import android.os.Looper
import android.widget.Toast
import com.google.firebase.messaging.FirebaseMessagingService
import com.google.firebase.messaging.RemoteMessage

// Aplikasi sedang terbuka: Android tidak menampilkan notifikasi sendiri, jadi tampilkan judulnya.
// Aplikasi tertutup: notifikasi ditampilkan sistem lewat channel yang dikirim server.
class Pesan : FirebaseMessagingService() {
    override fun onMessageReceived(m: RemoteMessage) {
        val judul = m.notification?.title ?: return
        Handler(Looper.getMainLooper()).post { Toast.makeText(applicationContext, judul, Toast.LENGTH_LONG).show() }
    }
}
