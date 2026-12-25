# Validação de segurança · SuperMarketAKD beta

**Escopo:** protótipo acadêmico local, de usuário único. Testes executados em instâncias SQLite temporárias e na aplicação própria, sem testar ou tentar comprometer servidores externos. Na API pública foram feitas somente consultas normais de leitura.

| Controle | Evidência e resultado |
|---|---|
| Cadastro, formato e limites | 38 ASSERTs da suíte akdLang aprovados, incluindo campos inválidos, controles de texto, caminho de imagem, duplicidade e limites de preço/quantidade. |
| Injeção e separação dados/comandos | Todos os valores variáveis de SQL são parâmetros JSON; cadastro com apóstrofo foi preservado. O SQL e endpoint são constantes. O subprocesso recebe argumentos separados, sem shell. Revisão de implementação; não constitui pentest completo. |
| Integridade de estoque | Entrada 12, saída 2; saída excessiva rejeitada. Oito retiradas concorrentes de duas unidades sobre saldo 10: exatamente cinco aprovaram; saldo final zero e histórico consistente. SQLite integrity_check e foreign_key_check aprovados. |
| Integração externa | HTTPS via AKNET, verificação de certificado obrigatória conforme documentação da biblioteca. Redirecionamentos desativados, host fixo, EAN limitado a dígitos, timeout 8 s, corpo máximo de 512 KiB, tipo JSON verificado. |
| Validação da resposta | Casos inválidos para moeda estrangeira, país/código divergente, valores negativos, acima do limite, centavos fracionários, data impossível/futura e estrutura incorreta rejeitados. Referência não substitui preço local. |
| Cache/indisponibilidade | Consulta real aprovou observação R$ 10,49 (21/12/2026). Consulta posterior retornou falha de transporte e preservou o cache. Em teste isolado com proxy indisponível, cache e preço local ficaram intactos; sem cache, nenhuma referência foi inventada. |
| Interface | Compilação GTK3, CSS, protocolo GIO assíncrono, conversão de preço, caminhos restritos e decodificação das 289 miniaturas aprovados sem display. Visual e interações completas ainda requerem teste em sessão gráfica. |
| Imagens | Somente miniaturas locais. Importação de PNG/JPEG selecionado pelo operador, até 16 MB e 12 MP, redimensionado e regravado como JPEG com nome aleatório. Caminhos de imagem inválidos rejeitados. Escolha gráfica de arquivo não foi homologada visualmente. |

## Proteções e pendências

- Um processo de consulta externa por vez, intervalo mínimo de 5 s na interface; sem retentativas automáticas. Sem credenciais ou tokens, somente GET, e sem enviar preço, estoque ou dados pessoais ao serviço externo. O código de barras e metadados normais de conexão são enviados.
- O preço de referência é de terceiros e pode ser antigo, promocional, incorreto ou inexistente. Nunca é tratado como preço de venda. Confirme o produto/EAN, data e local antes de tomar decisões comerciais.
- A execução pressupõe uma pasta local confiável sob controle do usuário. O script cria o banco com umask 077. Não há login interno, autorização por perfil, proteção contra adulteração por quem possui acesso ao arquivo, assinatura de histórico, criptografia de banco ou trilha de auditoria imutável. O arquivo não deve ser exposto em rede.
- Não há gestão de lotes, vencimentos, pesagem fracionária, impressão fiscal, NFC-e, integração com PDV, recuperação de desastres ou rotinas de backup automatizadas. Para uso real com múltiplos operadores, implementar RBAC, autenticação, logs auditáveis, backups e retenção; implantar em ambiente controlado e auditar separadamente.
- A verificação de certificado, limite do corpo e política de redirecionamento foram conferidas na documentação/código de uso da AKNET; não foi realizada auditoria TLS ou de dependências, nem fuzzing. Esta é uma validação funcional/de segurança de escopo limitado, não uma certificação de segurança.

Compilador validado: commit 1e6d1c37e773afb30d7d61ebfea4d27eea37578d do repositório akdLang, cujo banner ainda informa SV 1.0.0-alpha.1 (snapshot congelado usado nos testes). Nenhuma alteração no compilador ou repositório.
