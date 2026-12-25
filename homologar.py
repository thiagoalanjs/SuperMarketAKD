#!/usr/bin/env python3
"""SuperMarketAKD: execução isolada, evidência por cenário, JUnit e HTML."""
import argparse, datetime as dt, hashlib, html, json, os, platform, re, shlex
import shutil, sqlite3, subprocess, sys, tempfile, time
from pathlib import Path
from xml.etree import ElementTree as ET

ROOT=Path(__file__).resolve().parent
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--live',action='store_true',help='Executa uma consulta real ao Open Prices (condicionada ao serviço externo)')
parser.add_argument('--saida',type=Path,default=ROOT/'evidencias',help='Pasta de saída; cada corrida gera nova subpasta')
args=parser.parse_args()
stamp=dt.datetime.now(dt.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
os.umask(0o077)
out=(args.saida/stamp).resolve();out.mkdir(parents=True,exist_ok=False)
env=dict(os.environ)
env.pop('AKD_TEST_LIVE',None);env.pop('PYTHONOPTIMIZE',None)
compiler=env.get('AKDLANGC','akdlangc')
compiler_path=shutil.which(compiler)
if compiler_path:
    compiler=str(Path(compiler_path).resolve())
env['AKDLANGC']=compiler
cc=env.get('CC','cc')
def capture(cmd,wd=ROOT):
    try:
        p=subprocess.run(cmd,cwd=wd,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=15)
        return p.stdout.strip()
    except (OSError,subprocess.TimeoutExpired) as e:return str(e)

def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
meta={'inicio_utc':dt.datetime.now(dt.timezone.utc).isoformat(),'sistema':platform.platform(),
      'python':platform.python_version(),'sqlite_oraculo':sqlite3.sqlite_version,
      'compilador':capture([compiler,'--version']),
      'sha256_compilador':sha(Path(compiler)) if Path(compiler).is_file() else None,
      'cc':capture([cc,'--version']).splitlines()[0],
      'gtk_pkgconfig':capture(['pkg-config','--modversion','gtk+-3.0']),
      'live_solicitado':args.live}
checks=[]
def rec(id,name,status,log='',actual=''):
    checks.append(dict(id=id,cenario=name,status=status,evidencia=log,resultado=actual))
def run(label,cmd,wd,timeout=180):
    path=out/(label+'.log')
    t=time.monotonic()
    try:
        p=subprocess.run(cmd,cwd=wd,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,
                         errors='replace',timeout=timeout)
        code,lines=p.returncode,p.stdout
    except (OSError,subprocess.TimeoutExpired) as e:
        code=124;raw=getattr(e,'stdout','') or '';lines=(raw.decode(errors='replace') if isinstance(raw,bytes) else raw)+'\n'+str(e)
    path.write_text('$ '+shlex.join(map(str,cmd))+'\n'+lines+f'\nexit={code} tempo={time.monotonic()-t:.3f}s\n')
    print(label, 'exit='+str(code), flush=True)
    for l in lines.splitlines():
        if l.startswith(('PASS|','BLOCK|')): print(l,flush=True)
    return code,lines,path.name
core_names={}
for m in re.finditer(r'PASS\|(AKD-\d+)\|([^"\n]+)',(ROOT/'testes/test_core.akdl').read_text()):
    core_names[m[1]]=m[2]
int_names=dict(zip([f'INT-{i:02}' for i in range(1,11)],[
    'Catálogo e inicialização idempotente','Movimentação e saldo persistido','Operações inválidas não alteram o estoque',
    'Preço local em centavos','Cadastro e unicidade','Histórico cronológico','Concorrência de oito saídas',
    'Integridade relacional do SQLite','Fallback offline e preço local','Associação de foto e nome restrito']))
int_names.update({'INT-11':'Rejeição de setor inexistente e cadastro válido','INT-12':'Preservação de dados legados','INT-13':'EAN idempotente e rejeição de duplicidade preservam cache','INT-14':'Troca efetiva de EAN invalida cache','INT-15':'Protocolo de histórico vazio'})
gui_names={'GUI-01' :'CSS e contraste: validação sintática','GUI-02':'Conversão monetária (7 verificações)',
           'GUI-03':'Nome de arquivo (3 verificações)','GUI-04':'Decodificação das 289 imagens e miniaturas',
           'GUI-05':'Integração GIO assíncrona com worker','GUI-06':'Histórico vazio e preenchido (componente real)','GUI-07':'Opções dinâmicas sem duplicatas (GtkListStore)'}
def group(names,rc,lines,log):
    found={}
    for l in lines.splitlines():
        if l.startswith(('PASS|','BLOCK|')):
            typ,id,actual=l.split('|',2);found[id]=(typ,actual)
    first_missing=True
    for id,name in names.items():
        if id in found:rec(id,name,'APROVADO' if found[id][0]=='PASS' else 'BLOQUEADO',log,found[id][1])
        elif first_missing:
            rec(id,name,'FALHOU',log,'Não emitiu evidência de aprovação; consulte log.');first_missing=False
        else:rec(id,name,'NÃO EXECUTADO',log,'Etapa interrompida ou evidência ausente.')
    if rc and all(id in found for id in names):
        rec('ERR-'+log.split('.')[0], 'Encerramento da etapa', 'FALHOU',log,f'Código de saída {rc}')
def skip(names,why):
    for id,name in names.items():rec(id,name,'NÃO EXECUTADO',actual=why)
def flags(which):
    key='GTK_'+which
    if key in env:return shlex.split(env[key])
    return shlex.split(subprocess.check_output(['pkg-config','--'+which.lower(),'gtk+-3.0'],text=True,env=env))
manifest={}
with tempfile.TemporaryDirectory(prefix='akd-homologacao-') as t:
    work=Path(t)/'SuperMarketAKD';work.mkdir()
    for name in ['main.akdl','worker.akdl','pdv_main.akdl','pdv_worker.akdl','pdv-run.sh','pdv-lab.sh','build.sh','run.sh','test.sh']:
        shutil.copy2(ROOT/name,work/name)
    for name in ['lib','native','testes']:
        shutil.copytree(ROOT/name,work/name,ignore=shutil.ignore_patterns('*.so','*.o','*.pyc','__pycache__'))
    (work/'dados').mkdir()
    shutil.copy2(ROOT/'dados/catalogo.csv',work/'dados/catalogo.csv')
    # Only catalogued images are needed, not the user's database or photo history.
    import csv
    with (ROOT/'dados/catalogo.csv').open(encoding='utf-8') as f:
        imgs={row['imagem'] for row in csv.DictReader(f)}
    imgs.add('placeholder.jpg')
    (work/'dados/imagens').mkdir()
    for name in sorted(imgs):
        if Path(name).name!=name:raise ValueError('Nome inesperado no catálogo')
        shutil.copy2(ROOT/'dados/imagens'/name,work/'dados/imagens'/name)
    for p in sorted(work.rglob('*')):
        if p.is_file():manifest[str(p.relative_to(work))]=sha(p)
    manifest['homologar.py']=sha(ROOT/'homologar.py')
    rc,lines,log=run('01-build',['bash','build.sh'],work)
    build_ok=rc==0 and all((work/x).is_file() for x in ['SuperMarketAKD','supermarket-worker','native/libsupermarket.so','PDVAKD','pdv-worker','native/libpdv.so'])
    rec('BUILD-01','Compilação de executáveis akdLang e pontes GTK3','APROVADO' if build_ok else 'FALHOU',log,
        'Executáveis e biblioteca compartilhada gerados' if build_ok else 'Compilação incompleta')
    if build_ok:
        for name in ['SuperMarketAKD','supermarket-worker','native/libsupermarket.so','PDVAKD','pdv-worker','native/libpdv.so']:
            meta['sha256:'+name]=sha(work/name)
        group(core_names,*run('02-core',[compiler,'exec','testes/test_core.akdl'],work))
        group(int_names,*run('03-integracao',[sys.executable,'-u','testes/test_integration.py'],work))
        try:
            cmd=[cc,'-Wall','-Wextra',*flags('CFLAGS'),'testes/test_gui_headless.c',*flags('LIBS'),'-o','test-ui']
            rc,lines,log=run('04-build-gui-test',cmd,work)
            if rc==0:group(gui_names,*run('05-gui-headless',['./test-ui'],work))
            else:group(gui_names,rc,lines,log)
        except (OSError,subprocess.CalledProcessError) as e:
            group(gui_names,1,str(e),'')
        if args.live:
            rc,lines,log=run('06-api-real',[sys.executable,'-u','testes/test_live.py'],work,45)
            if rc==2 and 'BLOCK|LIVE-01|' in lines:
                group({'LIVE-01':'Consulta HTTPS real e persistência da referência'},0,lines,log)
            else:group({'LIVE-01':'Consulta HTTPS real e persistência da referência'},rc,lines,log)
        else:skip({'LIVE-01':'Consulta HTTPS real e persistência da referência'},'Opcional: execute com --live.')
    else:
        skip(core_names,'Build falhou');skip(int_names,'Build falhou');skip(gui_names,'Build falhou')
        skip({'LIVE-01':'Consulta HTTPS real e persistência da referência'},'Build falhou')
manual=[
 ('VIS-01','Abrir aplicativo nativo e conferir janela, cards e catálogo'),
 ('VIS-02','Abrir seletor de setores em tema claro e escuro; selecionar Padaria'),
 ('VIS-03','Pesquisar por SKU, nome e EAN; alternar filtro Reposição'),
 ('VIS-04','Selecionar produto; conferir foto; abrir e cancelar seletor de imagem'),
 ('VIS-05','Cadastrar produto de teste; incluir 12 unidades; retirar 2'),
 ('VIS-06','Tentar saída de 11 unidades; verificar aviso, saldo 10 e histórico'),
 ('VIS-07','Salvar preço R$ 12,99; reiniciar e confirmar persistência'),
 ('VIS-08','Consultar EAN conhecido; confirmar spinner, responsividade e status API/cache/sem dados'),
 ('VIS-09','Cadastro: seletores, contraste, marca/embalagem novas e erro mantém formulário'),
 ('VIS-10','Cadastro com filtro ativo mostra novo SKU e histórico vazio na janela')]
for id,name in manual:rec(id,name,'PENDENTE VISUAL',actual='Requer sessão GTK gráfica; roteiro em ROTEIRO_VISUAL.md.')
meta['fim_utc']=dt.datetime.now(dt.timezone.utc).isoformat()
counts={x:sum(c['status']==x for c in checks) for x in sorted(set(c['status'] for c in checks))}
failed=counts.get('FALHOU',0)>0
mandatory=[c for c in checks if c['id'].startswith(('BUILD-','AKD-','INT-','GUI-','ERR-'))]
gate='APROVADO' if mandatory and all(c['status']=='APROVADO' for c in mandatory) else 'NÃO APROVADO'
result={'ambiente':meta,'gate_automatico':gate,'contagens':counts,'cenarios':checks}
(out/'resultado.json').write_text(json.dumps(result,ensure_ascii=False,indent=2))
(out/'fontes.sha256').write_text(''.join(f'{h}  {p}\n' for p,h in manifest.items()))
suite=ET.Element('testsuite',name='SuperMarketAKD',tests=str(len(checks)),failures=str(counts.get('FALHOU',0)),
                skipped=str(sum(c['status'] not in ('APROVADO','FALHOU') for c in checks)))
for c in checks:
    tc=ET.SubElement(suite,'testcase',classname='SuperMarketAKD.'+c['id'].split('-')[0],name=c['id']+' '+c['cenario'])
    if c['status']=='FALHOU':ET.SubElement(tc,'failure',message=c['resultado']).text=c['evidencia']
    elif c['status']!='APROVADO':ET.SubElement(tc,'skipped',message=c['status']+': '+c['resultado'])
    ET.SubElement(tc,'system-out').text=c['resultado']+' '+c['evidencia']
ET.indent(suite);ET.ElementTree(suite).write(out/'junit.xml',encoding='utf-8',xml_declaration=True)
e=html.escape
rows=[]
for c in checks:
    css={'APROVADO':'ok','FALHOU':'bad'}.get(c['status'],'pending')
    link=f'<a href="{e(c["evidencia"])}">Log</a>' if c['evidencia'] else '—'
    rows.append(f'<tr><td>{e(c["id"])}</td><td>{e(c["cenario"])}</td><td class="{css}">{e(c["status"])}</td><td>{e(c["resultado"])}</td><td>{link}</td></tr>')
cards=''.join(f'<div class="card"><small>{e(k)}</small><strong>{v}</strong></div>' for k,v in counts.items())
(out/'relatorio.html').write_text(f'''<!doctype html><html lang="pt-BR"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SuperMarketAKD | Homologação</title><style>
*{{box-sizing:border-box}}body{{font:15px system-ui,sans-serif;background:#f2f6f3;color:#15382e;max-width:1300px;margin:0 auto;padding:28px}}
header{{background:#143b31;color:white;padding:28px;border-radius:16px}}h1{{margin:5px 0}}.cards{{display:flex;gap:12px;flex-wrap:wrap;margin:22px 0}}.card{{background:white;border:1px solid #dce8df;padding:16px;border-radius:12px;flex:1;min-width:150px}}small{{font-weight:600;display:block;color:#526f61}}strong{{font-size:28px}}table{{border-collapse:collapse;width:100%;background:white}}td,th{{padding:10px;text-align:left;border-bottom:1px solid #dbe7df;vertical-align:top}}th{{background:#dcece2}}.ok{{color:#14643c;font-weight:bold}}.bad{{color:#a12625;font-weight:bold}}.pending{{color:#895d13;font-weight:bold}}pre{{white-space:pre-wrap;background:white;padding:16px;border-radius:10px}}a{{color:#146a56}}footer{{margin:24px 0}}</style>
<header><small style="color:#b5dfcb">AKDLANG • VALIDAÇÃO DE APLICAÇÃO NATIVA</small><h1>SuperMarketAKD</h1><p>Gate automatizado: <b>{e(gate)}</b> • {e(meta['inicio_utc'])}</p></header>
<section class="cards">{cards}</section><p>Execução em cópia descartável. O banco do operador não é usado. Os dados artificiais aparecem somente em cenários controlados; a API real é uma etapa separada. A homologação comercial e a validação visual não estão cobertas pelo gate automático.</p>
<h2>Cenários e evidências</h2><table><thead><tr><th>ID</th><th>Cenário</th><th>Status</th><th>Resultado observado</th><th>Evidência</th></tr></thead><tbody>{''.join(rows)}</tbody></table>
<h2>Ambiente e rastreabilidade</h2><pre>{e(json.dumps(meta,ensure_ascii=False,indent=2))}</pre>
<footer><a href="resultado.json">JSON</a> · <a href="junit.xml">JUnit XML</a> · <a href="fontes.sha256">SHA-256 das fontes</a></footer></html>''')
print('Gate:',gate,'|',counts,'|',out)
# Optional live block is not a false pass: distinct exit 2. Mandatory failures exit 1.
sys.exit(1 if gate!='APROVADO' or failed else 2 if args.live and counts.get('BLOQUEADO',0) else 0)
