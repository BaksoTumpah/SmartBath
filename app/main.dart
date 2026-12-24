import 'dart:async';
import 'dart:io';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:firebase_core/firebase_core.dart';
import 'package:firebase_messaging/firebase_messaging.dart';
import 'package:file_picker/file_picker.dart';
import 'package:webview_flutter/webview_flutter.dart';
import 'package:webview_flutter_android/webview_flutter_android.dart';
import 'package:shared_preferences/shared_preferences.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  SystemChrome.setEnabledSystemUIMode(SystemUiMode.edgeToEdge);
  await Firebase.initializeApp();
  runApp(MaterialApp(
    title: 'SmartBath',
    debugShowCheckedModeBanner: false,
    theme: ThemeData(colorSchemeSeed: const Color(0xFF0E4F69), useMaterial3: true),
    darkTheme: ThemeData(colorSchemeSeed: const Color(0xFF63C8E6), brightness: Brightness.dark, useMaterial3: true),
    home: const Home(),
  ));
}

// Tab Lokal/Online milik halaman diteruskan ke aplikasi; tombol unduh APK diganti tombol alamat
const _js = r'''
(function(){
  document.querySelectorAll('.dl').forEach(function(e){e.remove()});
  var home=document.getElementById('home'), ver=home&&home.querySelector('.ver');
  if(ver&&!document.getElementById('appaddr')){
    var b=document.createElement('button'); b.id='appaddr'; b.className='alt'; b.textContent='Alamat alat dan suara notifikasi';
    b.onclick=function(){App.postMessage('alamat')}; home.insertBefore(b,ver);
  }
  var s=document.querySelector('.sw'); if(!s||s.dataset.b) return; s.dataset.b='1';
  s.addEventListener('click',function(e){
    var t=e.target.closest('a,span'); if(!t) return;
    e.preventDefault(); e.stopPropagation();
    App.postMessage(t.textContent.trim().toLowerCase());
  },true);
})();
''';

class Home extends StatefulWidget {
  const Home({super.key});
  @override
  State<Home> createState() => _HomeState();
}

class _HomeState extends State<Home> {
  late final WebViewController web;
  final ip = TextEditingController(text: 'bathtub.local');
  final online = TextEditingController(text: 'https://smartbath.abantuan35.workers.dev');
  Timer? tunggu; // batas waktu mode lokal sebelum pindah ke online
  bool pilihan = false; // tab yang terakhir dipilih pengguna (diingat)
  bool useOnline = false;
  bool loading = true, failed = false;

  @override
  void initState() {
    super.initState();
    web = WebViewController()
      ..setJavaScriptMode(JavaScriptMode.unrestricted)
      ..addJavaScriptChannel('App', onMessageReceived: (m) {
        if (m.message == 'alamat') {
          address();
        } else if (m.message == 'update') {
          updateApp();
        } else if (m.message == 'jauh') {
          jauh();
        } else {
          open(m.message == 'online');
        }
      })
      ..setNavigationDelegate(NavigationDelegate(
        onPageStarted: (_) => status(loading, false),
        onPageFinished: (_) {
          tunggu?.cancel();
          web.runJavaScript(_js);
          status(false, failed);
        },
        onWebResourceError: (e) {
          if (e.isForMainFrame ?? false) {
            status(false, true);
            jauh();
          }
        },
      ));
    // Unggah file (update firmware) dari halaman alat: buka pemilih file Android
    final pf = web.platform;
    if (pf is AndroidWebViewController) {
      pf.setOnShowFileSelector((params) async {
        final f = await FilePicker.pickFile();
        if (f == null) return <String>[];
        var path = f.path;
        if (path == null) {
          // tanpa alamat lokal: salin ke berkas sementara agar bisa dibaca halaman
          final tmp = File('${Directory.systemTemp.path}/${f.name}');
          await tmp.writeAsBytes(await f.readAsBytes());
          path = tmp.path;
        }
        return [File(path).uri.toString()];
      });
    }
    setup();
    SharedPreferences.getInstance().then((p) {
      ip.text = p.getString('ip') ?? ip.text;
      final o = p.getString('online') ?? '';
      if (o.isNotEmpty) online.text = o;
      open(p.getBool('mode') ?? false);
    });
    FirebaseMessaging.onMessage.listen((m) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text(m.notification?.title ?? '')));
      }
    });
  }

  void status(bool l, bool f) {
    if (mounted) setState(() { loading = l; failed = f; });
  }

  Future<void> setup() async {
    String msg;
    try {
      await FirebaseMessaging.instance.requestPermission();
      await FirebaseMessaging.instance.subscribeToTopic('bak');
      msg = 'Notifikasi aktif';
    } catch (e) {
      msg = 'Notifikasi gagal, buka ulang dengan internet aktif';
    }
    if (mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text(msg)));
  }

  Future<void> save(String k, String v) async => (await SharedPreferences.getInstance()).setString(k, v.trim());

  // Unduh APK terbaru dari GitHub lalu pasang (dikerjakan sisi Android)
  Future<void> updateApp() async {
    final bar = ScaffoldMessenger.of(context);
    bar.showSnackBar(const SnackBar(content: Text('Memeriksa versi aplikasi…'), duration: Duration(seconds: 90)));
    String msg;
    try {
      msg = await const MethodChannel('sb').invokeMethod<String>('update') ?? '';
    } on PlatformException catch (e) {
      msg = 'Update aplikasi gagal: ${e.message}';
    }
    bar.hideCurrentSnackBar();
    if (msg.isNotEmpty) bar.showSnackBar(SnackBar(content: Text(msg)));
  }

  // Alat tidak terjangkau di mode lokal: pindah ke online tanpa mengubah tab yang diingat
  void jauh() {
    if (!mounted || useOnline || !online.text.trim().startsWith('http')) return;
    tunggu?.cancel();
    ScaffoldMessenger.of(context).showSnackBar(const SnackBar(content: Text('Alat di luar jangkauan, pindah ke Online')));
    open(true, auto: true);
  }

  Future<void> open(bool isOnline, {bool auto = false}) async {
    tunggu?.cancel();
    setState(() => useOnline = isOnline);
    if (!auto) {
      pilihan = isOnline;
      (await SharedPreferences.getInstance()).setBool('mode', isOnline);
    }
    final target = isOnline ? online.text.trim() : 'http://${ip.text.trim()}';
    if (target.startsWith('http')) {
      status(true, false);
      web.loadRequest(Uri.parse(target));
      if (!isOnline) tunggu = Timer(const Duration(seconds: 6), jauh);
    } else {
      address();
    }
  }

  void address() => showModalBottomSheet(
        context: context,
        isScrollControlled: true,
        showDragHandle: true,
        builder: (c) => SingleChildScrollView(
          padding: EdgeInsets.fromLTRB(20, 0, 20, 20 + MediaQuery.of(c).viewInsets.bottom + MediaQuery.of(c).padding.bottom),
          child: Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: [
            Text('Alamat alat', style: Theme.of(c).textTheme.titleLarge),
            const SizedBox(height: 16),
            field(ip, 'IP lokal (Wi-Fi rumah)', 'ip'),
            const SizedBox(height: 12),
            field(online, 'Alamat server online', 'online'),
            const SizedBox(height: 16),
            FilledButton(
              style: FilledButton.styleFrom(minimumSize: const Size.fromHeight(52)),
              onPressed: () { Navigator.pop(c); open(pilihan); },
              child: const Text('Sambungkan'),
            ),
            const SizedBox(height: 8),
            TextButton.icon(
              onPressed: () => const MethodChannel('sb').invokeMethod('chan'),
              icon: const Icon(Icons.notifications_active_outlined),
              label: const Text('Atur suara notifikasi'),
            ),
            TextButton.icon(
              onPressed: () => const MethodChannel('sb').invokeMethod('url', 'http://${ip.text.trim()}/#pengaturan'),
              icon: const Icon(Icons.system_update_alt),
              label: const Text('Update firmware di browser'),
            ),
          ]),
        ),
      );

  Widget field(TextEditingController c, String label, String key) => TextField(
        controller: c,
        onChanged: (v) => save(key, v),
        keyboardType: TextInputType.url,
        autocorrect: false,
        decoration: InputDecoration(labelText: label, border: OutlineInputBorder(borderRadius: BorderRadius.circular(12))),
      );

  Widget cover(Color bg) => ColoredBox(
        color: bg,
        child: Center(
          child: Padding(
            padding: const EdgeInsets.all(32),
            child: Column(mainAxisSize: MainAxisSize.min, children: [
              if (failed) const Icon(Icons.wifi_off_rounded, size: 56) else const CircularProgressIndicator(),
              const SizedBox(height: 20),
              Text(failed ? 'Alat tidak terjangkau' : 'Menyambung…', style: Theme.of(context).textTheme.titleLarge, textAlign: TextAlign.center),
              if (failed) ...[
                const SizedBox(height: 8),
                Text(useOnline ? 'Periksa internet HP dan alamat server.' : 'Pastikan HP memakai Wi-Fi yang sama dengan alat.', textAlign: TextAlign.center),
                const SizedBox(height: 20),
                FilledButton(onPressed: () => open(useOnline, auto: true), child: const Text('Coba lagi')),
              ],
              const SizedBox(height: 8),
              if (failed) TextButton(onPressed: () => open(!useOnline), child: Text(useOnline ? 'Pakai mode lokal' : 'Pakai mode online')),
              TextButton(onPressed: address, child: const Text('Atur alamat')),
            ]),
          ),
        ),
      );

  @override
  Widget build(BuildContext context) {
    final dark = MediaQuery.of(context).platformBrightness == Brightness.dark;
    final bg = dark ? const Color(0xFF09161B) : const Color(0xFFF1F5F4);
    final icons = dark ? Brightness.light : Brightness.dark;
    web.setBackgroundColor(bg);
    return AnnotatedRegion<SystemUiOverlayStyle>(
      value: SystemUiOverlayStyle(
        statusBarColor: Colors.transparent,
        systemNavigationBarColor: bg,
        statusBarIconBrightness: icons,
        systemNavigationBarIconBrightness: icons,
      ),
      child: Scaffold(
        backgroundColor: bg,
        body: SafeArea(
          child: Stack(fit: StackFit.expand, children: [
            WebViewWidget(controller: web),
            if (loading || failed) cover(bg),
          ]),
        ),
      ),
    );
  }
}
