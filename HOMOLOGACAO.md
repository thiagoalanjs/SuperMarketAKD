# SuperMarketAKD | Suíte de homologação reproduzível

O objetivo é demonstrar que uma aplicação nativa escrita com a akdLang funciona de ponta a ponta em suas regras e integrações: GTK3 (ponte C limitada à apresentação), bibliotecas nativas akdLang, SQLite e API Open Prices. O programa de testes principal compila e roda o código real do aplicativo, e usa Python apenas para orquestração e consulta independente ao SQLite. Os 38 cenários de domínio usam `ASSERT` em akdLang.

## Como executar

Na pasta do projeto, já com os arquivos de correção aplicados:

```bash
python3 homologar.py
python3 homologar.py --live
```

O primeiro comando não depende do serviço externo; simula indisponibilidade e testa uma resposta JSON sintética explicitamente identificada, em banco descartável. O segundo acrescenta **uma consulta HTTPS real**, que pode ficar bloqueada se o serviço não responder ou não tiver observação válida. A referência não é uma cotação atual garantida de supermercado.

Pré-requisitos: compilador akdLang instalado no PATH, Python 3, compilador C, pkg-config, GTK3 de desenvolvimento, como na README. `AKDLANGC` permite escolher outro binário. A suíte não modifica o banco existente, compila em uma cópia temporária e cria apenas uma pasta de resultados no projeto.

## Gate e contagem

- BUILD-01: construção da ponte C/GTK3 e dos dois executáveis akdLang.
- AKD-01 a AKD-38: 38 ASSERTs individuais, banco em memória, domínio, validação de dados e preços.
- INT-01 a INT-15: 15 cenários em processos reais, SQLite inspecionado independentemente, concorrência, persistência e cache.
- GUI-01 a GUI-07: 7 cenários **sem tela**: parser CSS, conversão monetária, nomes de imagem, 289 imagens reais do catálogo decodificadas, subprocesso GIO assíncrono, texto de histórico e opções dinâmicas do catálogo. As 289 imagens são elementos verificados, não 289 casos de interface.
- LIVE-01: 1 cenário opcional com a API externa real.
- VIS-01 a VIS-10: 10 cenários manuais de tela, separados e pendentes até execução no Ubuntu (ver `ROTEIRO_VISUAL.md`).

61 cenários automatizados obrigatórios; 62 com a consulta real opcional. Um cenário pode conter várias verificações; não somamos ASSERTs internos como casos adicionais. Status por caso: APROVADO, FALHOU, BLOQUEADO, NÃO EXECUTADO ou PENDENTE VISUAL. Gate automático requer todos os 61 casos obrigatórios aprovados. O código de saída é 0 para gate obrigatório aprovado (incluindo live, quando solicitado e aprovado), 1 para falha e 2 quando live foi solicitado mas bloqueado. O resultado visual permanece separado.

## Evidências

Em `evidencias/<UTC>/`: `relatorio.html` (abra no navegador), `resultado.json`, `junit.xml` compatível com pipelines, logs de etapas com comandos/retornos e `fontes.sha256` (rastreabilidade de fontes/catalogo/imagens); o relatório inclui hash dos binários e versão do compilador. A tabela HTML referencia cada log. `evidencias-correcao/` contém a execução real feita na nuvem.

O gate não é uma certificação de segurança: valida invariantes locais e rejeição de entradas/dados externos incompatíveis; autenticação, RBAC, produção multiusuário, auditoria imutável, TLS independente e testes visuais completos permanecem fora deste escopo.
