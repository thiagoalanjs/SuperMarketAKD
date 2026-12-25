"""Validate pdv-lab.sh with a self-cleaning temporary parent."""
import os, sqlite3, subprocess, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="pdv-lab-test-") as temp:
    original=(root/'dados/estoque.db').exists()
    p=subprocess.run(['bash','pdv-lab.sh'],cwd=root,env=dict(os.environ,TMPDIR=temp),text=True,capture_output=True,timeout=45,check=True)
    lab=Path(p.stdout.strip()).resolve()
    assert lab.is_relative_to(Path(temp).resolve()) and lab.name.startswith('pdvakd-lab.')
    with sqlite3.connect(lab/'dados/estoque.db') as db:
        assert db.execute("select estoque,preco from produtos where sku='SKU-0001'").fetchone()==(1,1299)
        assert db.execute("select estoque,preco from produtos where sku='SKU-0002'").fetchone()==(10,899)
        assert db.execute("select estoque,preco from produtos where sku='7896791904336'").fetchone()==(3,1099)
        assert db.execute('select count(*) from produtos').fetchone()==(289,)
    assert (root/'dados/estoque.db').exists()==original
    print('PASS|PDV-L01|Laboratório separado com 289 produtos, três massas de teste e nenhuma criação de base operacional.')
