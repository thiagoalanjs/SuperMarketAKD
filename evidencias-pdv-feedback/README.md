# Homologação — feedback da inclusão no PDV
25/12/2026 · base main 0cb47e7 · compilador akdLang SV 1.0.0-alpha.1.

- Relato: ausência de resposta perceptível ao clicar em Adicionar.
- Revisão: o botão já estava conectado ao callback; a mensagem ficava no rodapé e a chamada bloqueava a interface. Não foi possível reproduzir a interação exata do usuário.
- Alteração: feedback destacado ao lado da entrada; worker assíncrono; desabilitação temporária durante a chamada; retorno de erro preservado; espaços nas extremidades do código ignorados.
- 25 cenários automatizados PDV aprovados (19 integração + 4 GTK headless + laboratório + novo GIO com worker real).
- 61 cenários obrigatórios de regressão do estoque aprovados; 1 consulta externa não executada e 10 verificações visuais pendentes.
- Teste automático do widget GTK via clique e Enter implementado em `./test-pdv-add.sh --visual`. Bloqueado no ambiente de execução, sem sessão gráfica; requer confirmação em desktop Linux.
- Nenhum banco operacional alterado. As evidências descrevem apenas os resultados efetivamente observados.
