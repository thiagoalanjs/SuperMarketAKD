"""Integration tests in isolated temp folder; no modification of user's DB."""
import csv, os, shutil, sqlite3, subprocess, tempfile
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
root=Path(__file__).resolve().parent.parent
assert (root/'supermarket-worker').exists(), 'execute build.sh first'
with tempfile.TemporaryDirectory(prefix='akd-estoque-') as td:
 wd=Path(td);(wd/'dados').mkdir()
 shutil.copy(root/'dados/catalogo.csv',wd/'dados/catalogo.csv')
 shutil.copy(root/'supermarket-worker',wd/'supermarket-worker')
 def run(*args,ok=True,env=None):
  p=subprocess.run([str(wd/'supermarket-worker'),*args],cwd=wd,env=env,text=True,capture_output=True,timeout=15)
  assert (p.returncode==0)==ok, (args,p.returncode,p.stdout,p.stderr)
  return p.stdout.strip()
 db=wd/'dados/estoque.db'
 assert run('init')=='OK'
 assert run('init')=='OK'
 count=len(list(csv.DictReader(open(wd/'dados/catalogo.csv',encoding='utf-8'))))
 with sqlite3.connect(db) as con:
  assert con.execute('select count(*) from produtos').fetchone()[0]==count
  assert con.execute('select sum(estoque),sum(preco) from produtos').fetchone()==(0,0)
 assert len(run('list').splitlines())==count+1
 run('move','SKU-0001','in','12','Teste inicial')
 run('move','SKU-0001','out','2','Venda')
 run('move','SKU-0001','out','11','Excesso',ok=False)
 run('move','SKU-0001','in','-1','Inválido',ok=False)
 run('move','SKU-0001','in','0','Inválido',ok=False)
 run('move','AUSENTE','in','1','Inválido',ok=False)
 run('price','SKU-0001','999')
 run('price','SKU-0001','-100',ok=False)
 run('add','LOCAL-001','','Pão d’água e queijo','Padaria','Loja','unidade')
 run('add','LOCAL-001','','Duplicado','Padaria','Loja','unidade',ok=False)
 run('ean','LOCAL-001','7896791904336',ok=False)
 assert 'AKDHIST1' in run('history','SKU-0001')
 # Concurrent stock withdrawals: the database must never admit a negative quantity.
 def withdraw(i):
  return subprocess.run([str(wd/'supermarket-worker'),'move','SKU-0001','out','2','Venda concorrente'],cwd=wd,text=True,capture_output=True,timeout=15).returncode==0
 with ThreadPoolExecutor(max_workers=4) as ex: success=sum(ex.map(withdraw,range(8)))
 assert success==5, success
 with sqlite3.connect(db) as con:
  assert con.execute("select estoque,preco from produtos where sku='SKU-0001'").fetchone()==(0,999)
  assert con.execute("select sum(delta),count(*) from movimentos where sku='SKU-0001'").fetchone()==(0,7)
  assert con.execute('pragma integrity_check').fetchone()[0]=='ok'
  assert not con.execute('pragma foreign_key_check').fetchall()
  assert con.execute("select nome from produtos where sku='LOCAL-001'").fetchone()[0]=='Pão d’água e queijo'
 # Deterministic offline test using a clearly synthetic reference confined to test DB.
 env=dict(os.environ,https_proxy='http://127.0.0.1:1',HTTPS_PROXY='http://127.0.0.1:1',NO_PROXY='',no_proxy='',ALL_PROXY='',all_proxy='')
 code='7896791904336'
 run('price',code,'1234')
 with sqlite3.connect(db) as con:
  con.execute("insert into referencia(sku,centavos,data,local,consultado) values(?,?,?,?,?)",(code,1111,'2026-01-01','FIXTURE DE TESTE',0))
 assert run('ref',code,env=env).startswith('CACHE:')
 assert run('ref','7898938890045',env=env).startswith('SEM DADOS:')
 with sqlite3.connect(db) as con:
  assert con.execute('select centavos,local from referencia where sku=?',(code,)).fetchone()==(1111,'FIXTURE DE TESTE')
  assert con.execute('select preco from produtos where sku=?',(code,)).fetchone()[0]==1234
  con.execute('delete from referencia where sku=?',(code,))
 run('photo','LOCAL-001','local-12345678-1234-1234-1234-123456789abc.jpg')
 run('photo','LOCAL-001','../fora.jpg',ok=False)
 with sqlite3.connect(db) as con:
  assert con.execute("select imagem from produtos where sku='LOCAL-001'").fetchone()[0]=='local-12345678-1234-1234-1234-123456789abc.jpg'
 # The reference network check is optional because the service and its data may change.
 if os.getenv('AKD_TEST_LIVE')=='1':
  code='7896791904336'
  run('price',code,'1234')
  response=run('ref',code)
  print('Consulta externa:',response)
  assert response.startswith('API:'), response
  with sqlite3.connect(db) as con:
   old=con.execute('select centavos,data,local,consultado from referencia where sku=?',(code,)).fetchone()
   assert old and old[0]>0 and con.execute('select preco from produtos where sku=?',(code,)).fetchone()[0]==1234
  env=dict(os.environ,https_proxy='http://127.0.0.1:1',HTTPS_PROXY='http://127.0.0.1:1',NO_PROXY='',no_proxy='',ALL_PROXY='',all_proxy='')
  assert run('ref',code,env=env).startswith('CACHE:')
  assert run('ref','7898938890045',env=env).startswith('SEM DADOS:')
  with sqlite3.connect(db) as con:
   assert con.execute('select centavos,data,local,consultado from referencia where sku=?',(code,)).fetchone()==old
   assert con.execute('select preco from produtos where sku=?',(code,)).fetchone()[0]==1234
  print('Referência de exemplo:', old[:3])
 print('Integração SQLite, catálogo, movimentos concorrentes, duplicidade, preço e persistência aprovados.')
