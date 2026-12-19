import 'package:flutter/material.dart';
import 'package:firebase_core/firebase_core.dart';
import 'package:firebase_messaging/firebase_messaging.dart';
import 'package:webview_flutter/webview_flutter.dart';
import 'package:shared_preferences/shared_preferences.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  await Firebase.initializeApp();
  runApp(const MaterialApp(title: 'SmartBath', home: Home()));
}

class Home extends StatefulWidget { const Home({super.key}); @override State<Home> createState() => _HomeState(); }

class _HomeState extends State<Home> {
  late final WebViewController web = WebViewController()
    ..setJavaScriptMode(JavaScriptMode.unrestricted)
    // switch sudah ada di aplikasi, sembunyikan yang di halaman
    ..setNavigationDelegate(NavigationDelegate(onPageFinished: (_) => web.runJavaScript("document.querySelectorAll('.sw,.dl').forEach(e=>e.remove())")));
  final ip = TextEditingController(text: 'bathtub.local');
  final online = TextEditingController();
  bool useOnline = false;
  String status = 'Mendaftarkan notifikasi…';

  @override
  void initState() {
    super.initState();
    setup();
    SharedPreferences.getInstance().then((p) {
      ip.text = p.getString('ip') ?? ip.text;
      online.text = p.getString('online') ?? '';
      open(p.getBool('mode') ?? false);
    });
    FirebaseMessaging.onMessage.listen((m) => ScaffoldMessenger.of(context)
        .showSnackBar(SnackBar(content: Text(m.notification?.title ?? ''))));
  }

  Future<void> setup() async {
    try {
      await FirebaseMessaging.instance.requestPermission();
      await FirebaseMessaging.instance.subscribeToTopic('bak');
      setState(() => status = 'Notifikasi aktif');
    } catch (e) {
      setState(() => status = 'Notifikasi gagal, buka ulang dengan internet aktif');
    }
  }

  // setiap ketikan langsung disimpan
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

  void address() => showDialog(context: context, builder: (c) => AlertDialog(
        title: const Text('Alamat alat'),
        content: Column(mainAxisSize: MainAxisSize.min, children: [
          TextField(controller: ip, onChanged: (v) => save('ip', v), decoration: const InputDecoration(labelText: 'IP lokal')),
          TextField(controller: online, onChanged: (v) => save('online', v), decoration: const InputDecoration(labelText: 'https://….workers.dev')),
        ]),
        actions: [TextButton(onPressed: () { Navigator.pop(c); open(useOnline); }, child: const Text('Selesai'))],
      ));

  @override
  Widget build(BuildContext context) => Scaffold(
        appBar: AppBar(title: const Text('SmartBath'),
            actions: [IconButton(onPressed: address, icon: const Icon(Icons.link))],
            bottom: PreferredSize(preferredSize: const Size.fromHeight(20), child: Text(status))),
        body: Column(children: [
          SegmentedButton<bool>(
            segments: const [ButtonSegment(value: false, label: Text('Lokal')), ButtonSegment(value: true, label: Text('Online'))],
            selected: {useOnline},
            onSelectionChanged: (v) => open(v.first),
          ),
          Expanded(child: WebViewWidget(controller: web)),
        ]),
      );
}
