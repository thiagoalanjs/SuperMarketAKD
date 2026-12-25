#!/usr/bin/env python3
"""Integração nativa PDVAKD; usa processos reais e SQLite descartável como oráculo."""
import argparse, json, os, shutil, sqlite3, subprocess, sys, tempfile, time, uuid
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from xml.etree import ElementTree as ET

ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--stress',type=int,default=1000,help='Vendas adicionais com saldo suficiente (0 desativa)')
parser.add_argument('--saida',type=Path,default=None)
args=parser.parse_args()
assert 0<=args.stress<=10000
start=time.monotonic()
results=[]
def record(code,msg):
    print(f'PASS|{code}|{msg}',flush=True);results.append({'id':code,'status':'APROVADO','resultado':msg})
def run(*command,ok=None):
    p=subprocess.run([str(wd/command[0]),*map(str,command[1:])],cwd=wd,text=True,capture_output=True,timeout=45)
    if ok is not None: assert (p.returncode==0)==ok,(command,p.returncode,p.stdout,p.stderr)
    return p
def pdv(*a,ok=True):return run('pdv-worker',*a,ok=ok).stdout.strip()
def stock(*a,ok=True):return run('supermarket-worker',*a,ok=ok).stdout.strip()
def sql(q,*a):
    with sqlite3.connect(db,timeout=30) as con:return con.execute(q,a).fetchall()
def create(cx='CAIXA-01'):
    i=str(uuid.uuid4());pdv('new',i,cx);return i
def summary(i):
    lines=pdv('summary',i).splitlines();h=lines[0].split('\t');assert h[0]=='AKDPDV1'
    return h,[line.split('\t') for line in lines[1:]]
def set_stock(s,quantity,price):
    stock('move',s,'in',quantity,'Massa de teste')
    stock('price',s,price)
def saldo(s):return sql('select estoque from produtos where sku=?',s)[0][0]
def movements(i):return sql('select sku,delta from movimentos where motivo=? order by sku','PDV '+i)
def pay(i,p,ok=True):return pdv('checkout',i,p,ok=ok)
def checkout_many(ids,p):
    def one(i):
        result=run('pdv-worker','checkout',i,p)
        return i,result.returncode,result.stdout.strip()
    with ThreadPoolExecutor(max_workers=min(100,len(ids))) as es:return list(es.map(one,ids))

try:
    with tempfile.TemporaryDirectory(prefix='pdv-test-') as temp:
        wd=Path(temp);(wd/'dados').mkdir()
        for f in ['pdv-worker','supermarket-worker']:shutil.copy2(ROOT/f,wd/f)
        shutil.copy2(ROOT/'dados/catalogo.csv',wd/'dados/catalogo.csv');db=wd/'dados/estoque.db'
        stock('init');assert sql('select count(*) from produtos')==[(289,)]
        set_stock('SKU-0001',20,1299);set_stock('SKU-0002',20,501)
        before=sql('select * from produtos order by sku');pdv('init');pdv('init')
        assert sql('select * from produtos order by sku')==before
        record('PDV-01','Migração idempotente; 289 produtos, preços e saldos anteriores preservados')
        i=create();j=create('CAIXA-02');assert summary(i)[0][1:3]==['ABERTO','CAIXA-01'] and summary(j)[0][2]=='CAIXA-02'
        pdv('new',i,'CAIXA-01',ok=False);pdv('new','invalido','CAIXA-01',ok=False)
        record('PDV-02','Dois carrinhos persistentes independentes; ID duplicado/inválido recusado')
        pdv('add',i,'SKU-0001','2');pdv('add',i,'SKU-0001','1');pdv('add',i,'SKU-0002','2')
        h,items=summary(i);assert h[3]=='4899' and len(items)==2 and items[0][2:] == ['3','1299','3897']
        assert saldo('SKU-0001')==20 and saldo('SKU-0002')==20 and summary(j)[1]==[]
        record('PDV-03','Carrinho acumula quantidade, soma exata 4899 centavos, sem reserva ou baixa antecipada')
        pdv('remove',i,'SKU-0002');assert summary(i)[0][3]=='3897'
        pdv('remove',i,'SKU-0002',ok=False);record('PDV-04','Remoção atualiza total, item ausente recusado')
        for code,q in [('SKU-0001','0'),('SKU-0001','-1'),('SKU-0001','1.5'),('SKU-0001','1001'),('SKU-0001','21'),('AUSENTE','1'),('SKU-0003','1')]:
            pdv('add',i,code,q,ok=False)
        assert summary(i)[0][3]=='3897';record('PDV-05','Sete entradas inválidas recusadas; carrinho inalterado (inclui produto sem preço)')
        pay(i,3896,False);assert saldo('SKU-0001')==20 and movements(i)==[];assert summary(i)[0][1]=='ABERTO'
        record('PDV-06','Pagamento insuficiente não baixa estoque e mantém carrinho aberto')
        pay(i,4000);h,_=summary(i);assert h[1:6]==['VENDIDO','CAIXA-01','3897','4000','103']
        assert saldo('SKU-0001')==17 and movements(i)==[('SKU-0001',-3)]
        record('PDV-07','Venda persistida e estoque baixado na mesma transação; troco 103')
        assert 'já registrada' in pay(i,4000);pay(i,5000,False);pdv('cancel',i,ok=False);pdv('add',i,'SKU-0001',1,ok=False);assert movements(i)==[('SKU-0001',-3)]
        record('PDV-08','Retry idempotente; pagamento divergente, edição e cancelamento de venda recusados')
        pdv('add',j,'SKU-0001','1');pdv('cancel',j);assert summary(j)[0][1]=='CANCELADO' and saldo('SKU-0001')==17 and movements(j)==[]
        record('PDV-09','Cancelamento de carrinho aberto não altera estoque')
        empty=create();pay(empty,100,False);assert movements(empty)==[];record('PDV-10','Carrinho vazio não pode ser finalizado')
        stale=create();pdv('add',stale,'SKU-0001',1);stock('price','SKU-0001',1399);pay(stale,2000,False);assert saldo('SKU-0001')==17 and movements(stale)==[]
        pdv('add',stale,'SKU-0001',1,ok=False);pdv('remove',stale,'SKU-0001');pdv('add',stale,'SKU-0001',1);pay(stale,1399);assert saldo('SKU-0001')==16
        record('PDV-11','Preço alterado após leitura exige revisão; venda revalidada com preço novo')
        # Retirada por estoque entre a leitura e o fechamento: nenhuma baixa parcial.
        stale2=create();pdv('add',stale2,'SKU-0001',1);pdv('add',stale2,'SKU-0002',20);stock('move','SKU-0002','out',1,'Venda externa teste')
        pay(stale2,100000,False);assert saldo('SKU-0001')==16 and saldo('SKU-0002')==19 and movements(stale2)==[]
        record('PDV-12','Estoque alterado pelo SuperMarketAKD após leitura impede venda integral')
        # Falha induzida exclusivamente no banco descartável após a primeira
        # baixa: comprova rollback real de movimento já processado.
        rollback=create();pdv('add',rollback,'SKU-0001',1);pdv('add',rollback,'SKU-0002',1)
        with sqlite3.connect(db) as con:
            con.execute("CREATE TRIGGER teste_falha BEFORE INSERT ON movimentos WHEN NEW.sku='SKU-0002' AND NEW.motivo=? BEGIN SELECT RAISE(ABORT,'falha de teste'); END".replace('?',"'PDV "+rollback+"'"))
        rejected=pay(rollback,2000,False);assert 'revertida' in rejected
        assert saldo('SKU-0001')==16 and saldo('SKU-0002')==19 and movements(rollback)==[] and summary(rollback)[0][1]=='ABERTO'
        with sqlite3.connect(db) as con:con.execute('drop trigger teste_falha')
        pay(rollback,2000);assert saldo('SKU-0001')==15 and saldo('SKU-0002')==18 and movements(rollback)==[('SKU-0001',-1),('SKU-0002',-1)]
        record('PDV-13','Falha induzida na segunda baixa revertem primeira baixa e venda; repetição posterior aprovada')
        ean=sql("select sku,ean from produtos where ean<>'' order by sku limit 1")[0];set_stock(ean[0],3,999);eanid=create();pdv('add',eanid,ean[1],1);pay(eanid,999);assert saldo(ean[0])==2
        record('PDV-14','Leitura de EAN real do catálogo encontra o produto e baixa estoque correto')
        set_stock('SKU-0003',1,1);ids=[create('CAIXA-01'),create('CAIXA-02')]
        for k in ids:pdv('add',k,'SKU-0003',1)
        r=checkout_many(ids,1);assert sum(rc==0 for _,rc,_ in r)==1 and saldo('SKU-0003')==0 and sum(len(movements(k)) for k in ids)==1,r
        record('PDV-15','Dois caixas concorrem pela última unidade: uma venda, uma rejeição, saldo zero')
        set_stock('SKU-0004',1,100);same=create();pdv('add',same,'SKU-0004',1)
        r=checkout_many([same]*10,100);assert all(rc==0 for _,rc,_ in r) and saldo('SKU-0004')==0 and movements(same)==[('SKU-0004',-1)],r
        record('PDV-16','Dez finalizações concorrentes do mesmo carrinho: uma única baixa, retries idempotentes')
        set_stock('SKU-0005',10,100);ids=[create(f'CAIXA-{k:02}') for k in range(1,101)]
        for k in ids:pdv('add',k,'SKU-0005',1)
        t=time.monotonic();r=checkout_many(ids,100);elapsed=time.monotonic()-t
        win=[k for k,rc,msg in r if rc==0];lose=[msg for k,rc,msg in r if rc!=0]
        assert len(win)==10 and len(lose)==90 and all('Estoque insuficiente' in msg for msg in lose),r
        assert saldo('SKU-0005')==0 and sum(len(movements(k)) for k in ids)==10
        record('PDV-17',f'100 caixas concorrentes disputam 10 unidades: 10 vendas, 90 recusas por saldo, estoque zero; {elapsed:.3f}s')
        if args.stress:
            set_stock('SKU-0006',args.stress,199)
            def sale(k):
                x=create(f'CAIXA-{k%100+1:02}');pdv('add',x,'SKU-0006',1);pay(x,200)
                return x
            t=time.monotonic()
            with ThreadPoolExecutor(max_workers=24) as es: sold=list(es.map(sale,range(args.stress)))
            elapsed=time.monotonic()-t
            assert saldo('SKU-0006')==0
            assert sql("select count(*),sum(c.total),sum(c.troco) from pdv_carrinhos c join pdv_itens i on i.carrinho=c.id where c.estado='VENDIDO' and i.sku='SKU-0006'")==[(args.stress,args.stress*199,args.stress)]
            record('PDV-18',f'{args.stress} vendas reais com 24 processos concorrentes; total {args.stress*199} centavos, troco {args.stress}, saldo zero; {elapsed:.3f}s')
        assert sql('pragma integrity_check')==[('ok',)] and not sql('pragma foreign_key_check')
        assert sql("select count(*) from pdv_carrinhos c where c.estado='VENDIDO' and c.total!=(select sum(i.centavos*i.quantidade) from pdv_itens i where i.carrinho=c.id)")==[(0,)]
        assert sql("select count(*) from pdv_carrinhos c join pdv_itens i on i.carrinho=c.id where c.estado='VENDIDO' and (select count(*) from movimentos m where m.motivo='PDV '||c.id and m.sku=i.sku and m.delta=-i.quantidade)!=1")==[(0,)]
        assert sql("select count(*) from pdv_carrinhos c where c.estado!='VENDIDO' and exists(select 1 from movimentos m where m.motivo='PDV '||c.id)")==[(0,)]
        record('PDV-19','Reconciliação completa: vendas, total, movimentos e SQLite íntegros; nenhum carrinho aberto/cancelado baixou estoque')
except Exception as e:
    results.append({'id':'ERRO','status':'FALHOU','resultado':str(e)});raise
finally:
    if args.saida:
        args.saida.mkdir(parents=True,exist_ok=True)
        data={'duracao_s':round(time.monotonic()-start,3),'stress':args.stress,'cenarios':results}
        (args.saida/'resultado-pdv.json').write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')
        suite=ET.Element('testsuite',name='PDVAKD',tests=str(len(results)),failures=str(sum(x['status']=='FALHOU' for x in results)))
        for x in results:
            tc=ET.SubElement(suite,'testcase',name=x['id']);ET.SubElement(tc,'system-out').text=x['resultado']
            if x['status']=='FALHOU':ET.SubElement(tc,'failure').text=x['resultado']
        ET.indent(suite);ET.ElementTree(suite).write(args.saida/'junit-pdv.xml',encoding='utf-8',xml_declaration=True)
