# Roteiro de homologação visual GTK3 (Ubuntu)

Os casos a seguir **não foram executados graficamente na nuvem**. Executar em uma cópia nova e descartável do projeto, nunca no banco de uso real. Salvar capturas de tela sem dados de terceiros. As evidências automatizadas estão em relatório separado; este roteiro não declara aprovação visual.

## Preparação
1. Extraia este pacote em uma pasta nova, com os arquivos de código e catálogo.
2. Instale as dependências da README original se necessário. Execute `./build.sh` e `./run.sh`.
3. Anote a versão do compilador (`akdlangc --version`), distribuição e tema, resolução da tela e horário. Crie pasta `evidencias-visuais/` e um registro `resultado-visual.csv` (ID; resultado; observado; arquivo; horário).
4. Use o SKU exclusivo `QA-VIS-001` para cadastro de teste. Se o cadastro gerar SKU automático, registre o SKU exibido. Não use o banco de produção. Nenhuma ação de compra/venda real ocorre.

| ID | Passos | Resultado esperado | Evidência sugerida |
|---|---|---|---|
| VIS-01 | Abra a janela. | Cards e 289 produtos iniciais; nenhuma quantidade ou preço inventado; título legível. | VIS-01.png |
| VIS-02 | Abra o seletor de setores, selecione Padaria; repita com tema claro e escuro. | Texto legível em todas as opções, opção destacada branca sobre verde, apenas o setor selecionado na tabela. | VIS-02-claro.png e VIS-02-escuro.png |
| VIS-03 | Pesquise por nome, SKU e EAN; alterne Reposição; limpe filtros. | Correspondências corretas, filtro respeita mínimo, lista total volta. | VIS-03.png |
| VIS-04 | Selecione um produto com foto e um com ilustração; abra e cancele a escolha de imagem. | Foto/ilustração e crédito corretos; cancelar não altera imagem. | VIS-04.png |
| VIS-05 | Cadastre produto exclusivo com nome Teste de estoque, setor Padaria; lance entrada 12, saída 2. | Cadastro aparece; saldo 10, dois registros com deltas +12 e -2. | VIS-05.png |
| VIS-06 | Solicite saída 11 no produto do VIS-05. | Aviso de rejeição; saldo continua 10; histórico não ganha movimento. | VIS-06.png |
| VIS-07 | Salve preço local 12,99 no produto anterior; feche e abra a aplicação. | Saldo 10, preço R$ 12,99, histórico preservado. | VIS-07.png |
| VIS-08 | Selecione o EAN 7896791904336; clique em consultar referência. Durante a espera, alterne a seleção. | Interface responde; spinner/status; com observação válida, exibe origem, data e valor, sem alterar preço de venda. Em indisponibilidade, cache explícito ou SEM DADOS. Selecione novamente o produto para conferir. | VIS-08.png |

| VIS-09 | Com tema escuro, abra Cadastrar produto. Selecione setor, marca e embalagem; digite marca e embalagem novas. Tente cadastrar SKU já existente. Corrija o SKU e confirme. | Rótulos e opções legíveis, erro no próprio formulário com valores preservados; novos valores cadastrados e disponíveis em novo formulário. | VIS-09.png |
| VIS-10 | Aplique filtro Bebidas e cadastre item de Padaria com SKU novo. Abra o histórico. | Filtros limpos após sucesso, novo SKU selecionado; histórico mostra “Nenhuma movimentação realizada.” | VIS-10.png |

Marque **APROVADO** apenas após comparar o observado com o esperado. **FALHOU** se houver divergência; **BLOQUEADO** se não for possível executar; **NÃO EXECUTADO** caso ainda não tenha sido testado. Registre os resultados reais. Não transforme indisponibilidade da API em aprovação de uma consulta live.

## Critério de liberação da demonstração
- Gate automatizado obrigatório aprovado.
- Cenários visuais executados e sem divergências impeditivas.
- Consulta real demonstrada pelo menos uma vez; cache offline verificado separadamente.
- A demonstração não equivale à certificação comercial ou segurança absoluta.
