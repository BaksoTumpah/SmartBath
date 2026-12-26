// Dijalankan aplikasi di setiap halaman: tab Lokal/Online diteruskan ke aplikasi; tautan unduh APK diganti tombol alamat
(function(){
  document.querySelectorAll('.dl').forEach(function(e){e.hidden=true});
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
