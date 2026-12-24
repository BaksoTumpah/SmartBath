# Membuat include/certs.h: sertifikat akar (dari paket certifi/Mozilla) untuk memeriksa HTTPS GitHub saat update otomatis.
# Pakai: pip install certifi && python3 tools/certs.py
import re, certifi
MAU = ['ISRG Root X1','ISRG Root X2','DigiCert Global Root G2','DigiCert Global Root G3',
       'USERTrust RSA Certification Authority','USERTrust ECC Certification Authority',
       'Sectigo Public Server Authentication Root R46','Sectigo Public Server Authentication Root E46']
t = open(certifi.where(), encoding='utf-8').read()
out, ada = [], []
for m in re.finditer(r'# Label: "([^"]+)"[\s\S]*?(-----BEGIN CERTIFICATE-----[\s\S]*?-----END CERTIFICATE-----)', t):
    if m.group(1) in MAU: out.append(m.group(2)); ada.append(m.group(1))
assert len(ada) == len(MAU), set(MAU) - set(ada)
open('include/certs.h','w').write('#pragma once\n// Dibuat oleh tools/certs.py, jangan diubah manual\nconst char ROOT_CA[] = R"PEM(\n' + '\n'.join(out) + '\n)PEM";\n')
print(len(ada), 'sertifikat')
