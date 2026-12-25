"""Uma consulta real somente leitura ao Open Prices; banco descartável."""
import shutil, sqlite3, subprocess, sys, tempfile
from pathlib import Path
from datetime import date
root=Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix='akd-api-real-') as tmp:
    wd=Path(tmp)
    (wd/'dados').mkdir()
    shutil.copy2(root/'supermarket-worker',wd/'supermarket-worker')
    shutil.copy2(root/'dados/catalogo.csv',wd/'dados/catalogo.csv')
    def worker(*args):
        p=subprocess.run([str(wd/'supermarket-worker'),*args],cwd=wd,text=True,capture_output=True,timeout=25)
        print(p.stdout.strip(), flush=True)
        if p.stderr: print(p.stderr, file=sys.stderr)
        assert p.returncode==0,p.returncode
        return p.stdout.strip()
    code='7896791904336'
    worker('init')
    worker('price',code,'1234')
    r=worker('ref',code)
    with sqlite3.connect(wd/'dados/estoque.db') as con:
        assert con.execute('select preco from produtos where sku=?',(code,)).fetchone()==(1234,)
        obs=con.execute('select centavos,data,local from referencia where sku=?',(code,)).fetchone()
        if r.startswith('SEM DADOS:'):
            assert obs is None
            print('BLOCK|LIVE-01|Serviço externo não forneceu observação válida; não houve invenção de preço')
            sys.exit(2)
        assert r.startswith('API:') and obs and 0<obs[0]<=100000000 and date.fromisoformat(obs[1])<=date.today()
        print(f'PASS|LIVE-01|API real; EAN={code}; centavos={obs[0]}; data={obs[1]}; local={obs[2]}; preço local=1234')
