# SuperMarketAKD · beta acadêmica

Sistema de estoque desktop nativo (Ubuntu/Linux), escrito em akdLang com uma ponte de interface GTK3/GIO em C. Nenhum servidor web, nenhum banco externo necessário.

## Instalação e execução

Com a akdLang beta instalada e disponível como `akdlangc`:

```bash
sudo apt install build-essential pkg-config libgtk-3-dev python3
./build.sh
./run.sh
```

Ou compile com `AKDLANGC=/caminho/akdlangc ./build.sh`. O SQLite é criado em `dados/estoque.db` na primeira abertura. O pacote não contém banco preenchido nem executáveis pré-compilados. Estoque e preços de venda começam zerados/não cadastrados: nenhuma quantidade nem preço de loja é inventado. O `run.sh` usa umask 077.

## Recursos

- Catálogo inicial de **289 itens em 12 setores**, com 209 tipos genéricos e 80 produtos com código de barras retornado pela fonte externa. 71 fotos de produtos obtidas de Open Food Facts e 218 ilustrações originais claramente identificadas. Não existe uma lista única de todos os SKUs dos supermercados brasileiros; o catálogo é extensível.
- Pesquisa por nome, SKU ou código de barras; filtro de setor e reposição.
- Indicadores de produtos, unidades disponíveis, estoque baixo (saldo menor ou igual a 5) e valor a preço de venda.
- Cadastro de produtos, vinculação de código de barras, foto local PNG/JPEG, entradas e saídas com motivo, histórico por produto.
- Preço de venda registrado em centavos inteiros (zero = não definido). O saldo jamais fica negativo nas operações suportadas.
- Consulta assíncrona, sob demanda, a uma API externa. A referência exibida tem data da observação, local e momento da consulta. Esta referência **nunca** altera o preço de venda automaticamente.
- Cache SQLite para consulta indisponível, com aviso explícito. Sem cache, sem valor inventado.
- O estoque trabalha com unidades inteiras de SKU/embalagem, inclusive itens hortifrúti catalogados por pacote de 1 kg ou unidade. Não é um sistema fiscal ou de pesagem.

## Atualização corretiva (25/12/2026)

- Cadastro com seletores para setor, marca e embalagem; marca e embalagem permitem novos valores.
- Validação dos 12 setores oficiais; erro mantém os campos preenchidos.
- Estado vazio no histórico e preservação do cache ao reassociar o mesmo EAN.
- Ajuste de contraste do diálogo e seleção automática do produto cadastrado.
- Sem migração de schema ou sobrescrita do SQLite existente.

**Validação:** 61 cenários obrigatórios, 1 consulta HTTPS real e 1 teste separado de atualização aprovados. 10 cenários visuais pendentes. Consulte [homologação](HOMOLOGACAO.md), [resultado da campanha](evidencias-correcao/resultado.json), [log de atualização](evidencias-correcao/07-upgrade.log) e [roteiro visual](ROTEIRO_VISUAL.md).

## Integração PDVAKD (laboratório)

A aplicação agora possui um segundo executável nativo conectado ao mesmo SQLite. Carrinhos, vendas, troco e baixa atômica são implementados em akdLang; o pagamento é **simulado**, sem documento fiscal. Para testar dois caixas sem tocar no seu banco existente, siga o [guia PDVAKD](PDVAKD.md). Os testes concorrentes são reproduzíveis com `./test-pdv.sh`.

## API real de preços

Open Prices, mantida pelo Open Food Facts:
https://prices.openfoodfacts.org/api/docs

A API é colaborativa; consultas atuais não significam preços coletados hoje, e muitos códigos podem não ter observações em BRL. O endpoint consulta por código de barras com filtros de moeda, país e tipo de produto. A aplicação confirma os mesmos campos na resposta, ignora observações incompatíveis e exibe a data real da coleta. Para consultar, selecione por exemplo o SKU/código `7896791904336` (Leite Fermentado Desnatado com Preparado de Fruta) e clique em **Consultar preço externo**. Na validação de 25/12/2026 a API devolveu R$ 10,49, observado em 21/12/2026, Internacional Supermercado / Cariacica (ES). Em consulta posterior sem resposta, a referência anterior permaneceu no cache. Esses valores não são chumbados no aplicativo.

Produtos genéricos não têm EAN fictício. Vincule um código real da embalagem para a consulta; se o código já estiver no catálogo, use o cadastro existente. A fonte colaborativa não substitui uma integração comercial com distribuidor, atacadista ou o sistema de preços contratado pela loja.

## Arquitetura

```text
SuperMarketAKD/
  main.akdl            # entrada gráfica
  worker.akdl          # comandos e lógica de negócio
  lib/estoque.akdl     # SQLite, cadastro, preço, movimentos
  lib/precos.akdl      # API HTTPS, validação, referência e cache
  native/              # FFI + GTK3/GIO, não calcula saldo nem preços
  dados/catalogo.csv   # catálogo inicial e crédito de cada imagem
  dados/imagens/       # miniaturas locais
  testes/              # testes akdLang, integração e interface headless
  SEGURANCA.md         # controles, resultados e limites
```

Bibliotecas nativas akdLang: AKDB, AKNET, AKJSON, AKCSV, AKSTR, AKREGEX, AKCONVERT, AKTIME, AKMATH e AKSYS. SQLite usa consultas parametrizadas; uma trigger aplica a movimentação e registra o evento atomicamente. Cada operação de preço mantém o valor em centavos. GTK consome o worker como subprocesso com argumentos separados; operações externas não bloqueiam a janela.

## Testes

Depois de `./build.sh`:

```bash
./test.sh
# Opcional, requer internet e uma observação disponível no serviço:
AKD_TEST_LIVE=1 ./test.sh
```

A campanha determinística usa bancos temporários e uma referência de teste claramente delimitada, nunca o banco do usuário. A opção live faz uma chamada real e falha se a API estiver indisponível ou não houver registro. Foi feita também validação headless de CSS, miniaturas e protocolo GIO. A janela completa e o fluxo de clique precisam ser confirmados em Ubuntu com sessão gráfica; não foram visualmente homologados no ambiente headless.

## Origem e licenças

Dados de produtos: Open Food Facts/Open Prices, licenciados como ODbL (conteúdo sob DbCL), consulta em 25/12/2026. Imagens de produtos: colaboradores do Open Food Facts, CC BY-SA; miniaturas adaptadas (redimensionadas e colocadas em fundo branco). Para cada imagem externa, `dados/catalogo.csv` inclui URL e crédito; o EAN liga ao cadastro em https://world.openfoodfacts.org/product/EAN (substitua EAN pelo código). As ilustrações restantes são originais, não fotografias de produtos.
- https://openfoodfacts.github.io/documentation/docs/Product-Opener/api/tutorials/license-be-on-the-legal-side/
- https://openfoodfacts.github.io/open-prices/guides/data/
- https://creativecommons.org/licenses/by-sa/3.0/
- https://opendatacommons.org/licenses/odbl/1-0/

Nenhum envio de fotos, cadastros ou movimentos a serviços externos é realizado. Fotos locais só ficam na pasta da aplicação. Dados de catálogo compartilhados sob a licença original; dados operacionais da loja permanecem separados por natureza e uso.
# SuperMarketAKD
