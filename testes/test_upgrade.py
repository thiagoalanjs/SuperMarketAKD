"""Regressão de atualização: original beta + pacote incremental, sem banco de uso real."""
import sqlite3, subprocess, tempfile, zipfile, sys
from pathlib import Path
if len(sys.argv)!=3:
    raise SystemExit("Uso: python3 testes/test_upgrade.py SuperMarketAKD-beta.zip SuperMarketAKD-Correcao.zip")
with tempfile.TemporaryDirectory(prefix="akd-upgrade-") as td:
    td=Path(td)
    # Arquivos de distribuição conhecidos fornecidos explicitamente pelo operador.
    with zipfile.ZipFile(sys.argv[1]) as z: z.extractall(td)
    root=td/'SuperMarketAKD'
    def run(*args):
        print("$",*args,flush=True)
        subprocess.run(args,cwd=root,check=True)
    run("bash","build.sh")
    run("./supermarket-worker","init")
    run("./supermarket-worker","move","SKU-0001","in","10","Teste migracao")
    run("./supermarket-worker","price","SKU-0001","1299")
    with sqlite3.connect(root/'dados/estoque.db') as c:
        c.execute("insert into referencia values('7896791904336',1049,'2026-12-21','Fixture de migracao',123456)")
        c.commit()
        before=list(c.iterdump())
    with zipfile.ZipFile(sys.argv[2]) as z:
        assert not any(p.startswith("dados/") for p in z.namelist())
        z.extractall(root)
    run("bash","build.sh")
    run("./supermarket-worker","init")
    with sqlite3.connect(root/'dados/estoque.db') as c:
        assert list(c.iterdump())==before
        assert c.execute("select estoque,preco from produtos where sku='SKU-0001'").fetchone()==(10,1299)
        assert c.execute("select count(*) from movimentos").fetchone()==(1,)
        assert c.execute("select centavos from referencia where sku='7896791904336'").fetchone()==(1049,)
    print("PASS|UPGRADE-01|Dump lógico integral idêntico; saldo 10, preço 1299, histórico e cache preservados.")
