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
  runApp(const MaterialApp(title: 'SmartBath', debugShowCheckedModeBanner: false, home: Home()));
}

// Tab Lokal/Online milik halaman diteruskan ke aplikasi; tombol unduh APK dihapus
const _js = r'''
(function(){
  document.querySelectorAll('.dl').forEach(function(e){e.remove()});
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
  final online = TextEditingController();
  bool useOnline = false;

  @override
  void initState() {
    super.initState();
    web = WebViewController()
      ..setJavaScriptMode(JavaScriptMode.unrestricted)
      ..addJavaScriptChannel('App', onMessageReceived: (m) => open(m.message == 'online'))
      ..setNavigationDelegate(NavigationDelegate(onPageFinished: (_) => web.runJavaScript(_js)));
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
      online.text = p.getString('online') ?? '';
      open(p.getBool('mode') ?? false);
    });
    FirebaseMessaging.onMessage.listen((m) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text(m.notification?.title ?? '')));
      }
    });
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

  Future<void> open(bool isOnline) async {
    setState(() => useOnline = isOnline);
    (await SharedPreferences.getInstance()).setBool('mode', isOnline);
    final target = isOnline ? online.text.trim() : 'http://${ip.text.trim()}';
    if (target.startsWith('http')) {
      web.loadRequest(Uri.parse(target));
    } else {
      address();
    }
  }

  void address() => showDialog(
        context: context,
        builder: (c) => AlertDialog(
          title: const Text('Alamat alat'),
          content: Column(mainAxisSize: MainAxisSize.min, children: [
            TextField(controller: ip, onChanged: (v) => save('ip', v), decoration: const InputDecoration(labelText: 'IP lokal')),
            TextField(controller: online, onChanged: (v) => save('online', v), decoration: const InputDecoration(labelText: 'https://….workers.dev')),
          ]),
          actions: [
            TextButton(onPressed: () => const MethodChannel('sb').invokeMethod('chan'), child: const Text('Suara notifikasi')),
            TextButton(onPressed: () => const MethodChannel('sb').invokeMethod('url', 'http://${ip.text.trim()}/#pengaturan'), child: const Text('Update di browser')),
            TextButton(onPressed: () { Navigator.pop(c); open(useOnline); }, child: const Text('Selesai')),
          ],
        ),
      );

  @override
  Widget build(BuildContext context) {
    final dark = MediaQuery.of(context).platformBrightness == Brightness.dark;
    final bg = dark ? const Color(0xFF2B1A29) : const Color(0xFFD6D2A4);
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
          child: Stack(children: [
            WebViewWidget(controller: web),
            Positioned(
              right: 12,
              bottom: 12,
              child: Opacity(opacity: .7, child: FloatingActionButton.small(onPressed: address, child: const Icon(Icons.link))),
            ),
          ]),
        ),
      ),
    );
  }
}
