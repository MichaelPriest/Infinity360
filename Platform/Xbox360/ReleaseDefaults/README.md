# INFINITY 360 — Recursos

Instale em pasta separada. A Home, biblioteca, catálogo de homebrew, XboxUnity, IPTV e operações de arquivos pessoais mantêm as confirmações existentes. Não substitua a dashboard de boot.

A lista inicial inclui TV Câmara, TV Senado e TV Brasil. O pacote principal inclui FFmpeg para HLS, TS e MP4. Os endereços podem mudar e a reprodução no console ainda não foi validada. Listas autorizadas adicionais podem ser colocadas em MenuPreview/Listas. Nenhuma credencial é distribuída.

Plugins locais: instale um XEX autorizado e seu manifesto em MenuPreview/Plugins ou na pasta Plugins da aplicação. Plugins residentes são inventariados via launch.ini; não são carregados automaticamente. FTP, SMB, montagem de pacotes e controle de energia mantêm suas configurações e limites próprios. Nenhum plugin proprietário é distribuído.

## Controle e configurações

Abra o Guide com L3 e selecione Configurações > Sistema > Recursos. LB e RB mudam de grupo. Use cima e baixo para escolher o recurso, A duas vezes para confirmar e B para cancelar. A indicação de recurso habilitado representa a preferência gravada. Alguns serviços só iniciam ao reabrir a dash.

Para trocar de controle, deixe os dois em repouso e use o direcional, o analógico esquerdo ou L3 no novo controle. Se o controle desconectar durante uma confirmação, faça a seleção novamente. O diagnóstico de entrada mostra o slot XAM de 0 a 3 e exibe -1 quando nenhum controle está conectado.

No IPTV, use o analógico esquerdo ou o direcional para navegar no Guide, na lista de canais ou na seleção de qualidade. Durante a reprodução sem menus, o analógico não troca de canal nem avança o vídeo.

## Catalogos incluidos

A Store traz os sete registros anteriores e cinco pacotes adicionais em snapshots de releases oficiais Nexus, X-Store e Homebrew. Os TSVs em StoreCatalogs sao carregados offline somente quando seus tamanhos e SHA-256 correspondem a infinity360-providers.tsv ou a configuracao pessoal. LB em Fontes revisa o arquivo de importacao pessoal; se ausente, revisa as fontes do pacote para incorporar os novos defaults. O catalogo remoto original dessas outras lojas nao foi presumido.

A playlist.m3u inclui a TV publica brasileira e duas fontes legislativas internacionais. Consulte IPTV-FONTES.txt para endereços, termos e resultado de validacao dos manifestos. O ZIP de atualizacao somente da dashboard preserva os dados do usuario; copie os TSVs e a lista do ZIP completo se desejar os novos recursos em uma instalacao existente. Preserve sua playlist pessoal e use uma copia em Listas/TV.

## Listas IPTV adicionais

Copie listas M3U/M3U8 autorizadas em MenuPreview/Listas (TV, Filmes, Series, Animes, Desenhos, Nexus e Series360), ou nas pastas IPTV, Nexus, Series360, Cinema e Andromeda. A descoberta percorre até três níveis internos, 128 diretórios e 512 listas. Abra Cloud360 > Fontes e selecione a lista; Y atualiza a descoberta. Cada catálogo é carregado separadamente para preservar caminhos relativos, logos e XMLTV. Os endereços continuam sujeitos à política de rede e compatibilidade do player. Referências externas sem integração não são reproduzidas. Não inclui listas proprietárias nem credenciais.

## Rede IPTV

O pacote unificado inclui infinity360-iptv-network.txt com OPEN. Em Cloud360 > Fontes, X alterna entre OPEN e RESTRICTED (ou edite o arquivo em MenuPreview). OPEN aceita endereços HTTP/HTTPS válidos em portas alternativas sem cadastro de domínio; HTTP não é criptografado. TLS continua validado, redirecionamentos permanecem desativados e os formatos de mídia suportados continuam limitados. Sem arquivo, o IPTV usa OPEN. Arquivo inválido mantém o modo restrito.

O pacote inclui infinity360-store-network.txt com OPEN para servidores HTTPS personalizados da loja e downloads nativos. Use RESTRICTED para limitar aos domínios de infinity360-store-hosts.txt na porta 443. A ausência desse arquivo de modo ou conteúdo inválido mantém a loja restrita. A configuração da loja não amplia os servidores do IPTV restrito. Use catálogos confiáveis e confira a origem dos pacotes antes de instalar.

## Biblioteca e scripts

Sistema > Discos > START abre Pastas de varredura XEX. X habilita/desabilita; esquerda/direita ajustam profundidade individual de 0 (somente pasta) a 16; Y varre novamente; A abre Arquivos, onde Esquerda na pasta registra/remove caminhos personalizados. LB/RB alterna entre XEX e pacotes GOD/XBLA. No gerenciador de arquivos, Esquerda abre a confirmação: A alterna raiz XEX e X alterna raiz de pacotes. A raiz de pacotes deve conter diretórios TitleID/Tipo (por exemplo, 4D5307E6/00007000). Pacotes importados pela dashboard mantêm sua busca própria; apenas a indexação é alterada.

Em **Sistema > Plugins > BACK > Scripts Lua**, use LB/RB para alternar entre Utilitários, Filtros, Ordenação e Legendas. Y atualiza os arquivos disponíveis. A seleção de filtros, ordenação e legendas dura a sessão.

| Categoria | Pasta em MenuPreview | Controle |
| --- | --- | --- |
| Utilitários | `Scripts/` | A executa o arquivo Lua e exibe o resultado |
| Filtros | `Scripts/Filters/` | A aplica os índices selecionados pelo script. X limpa o filtro |
| Ordenação | `Scripts/Sorts/` | A aplica a sequência completa de índices. X limpa a ordenação |
| Legendas | `Scripts/Subtitles/` | A aplica a legenda sob os jogos. X restaura a apresentação padrão |

Os arquivos de legenda incluídos mostram Title ID, versão, dispositivo ou tipo de conteúdo. Você pode editá-los e reaplicá-los. Na biblioteca, RS restaura a ordenação nativa e a aba Fixados mantém a ordem manual. Consulte os exemplos e os limites da API v5 em `Platform/Xbox360/docs/LUA-API.md` no repositório.

Compatibilidade inicial: filtros Aurora de um callback em GameListFilterCategories.User e ordenações GameListSorters (ASC/DESC) podem ser executados nas categorias correspondentes quando utilizam campos suportados. Consulte LUA-API.md. Não é compatibilidade integral.

V0.3.15: GameListSubtitles aceita um callback simples com campos suportados; em Sorts, esquerda/direita escolhem crescente/decrescente antes de A aplicar.

START em Scripts Lua abre o repositório local. A instala e X remove com confirmação; Y relê o catálogo. Inclui três scripts próprios; valida tamanho e SHA-256 e não sobrescreve alterações locais. Sincronização remota pendente.

V0.3.17: catálogo V2 permite baixar fontes HTTPS ausentes ou inválidas por entrada confirmada. Reutiliza HTTPS da Store (host exato, TLS, CA e tamanho/SHA-256). Não sobrescreve destino existente. Y relê manifesto local; sincronização de novos manifestos pendente.

V0.3.18: BACK > Sincronizar manifesto HTTPS no repositório sincroniza um manifesto fixado em source.tsv, com confirmação, TLS e SHA-256. Cache remoto separado; catálogo local de fallback. Para novas versões do catálogo, configure um novo pin confiável. Nenhuma instalação automática.

V0.3.19: A atualiza scripts gerenciados com recibo SHA-256 e backup da primeira versão. LB restaura a original com confirmação. Scripts modificados ou antigos sem recibo não são sobrescritos; X remove apenas correspondência exata ao catálogo e seu backup gerenciado. Sem execução automática.

V0.3.20: sources.tsv configura até sete repositórios adicionais; RB seleciona fonte, BACK > Sincronizar manifesto HTTPS sincroniza com confirmação. Cada fonte tem cache próprio, pin SHA-256 e prefixo de nomes instalados. Cadastro por arquivo local; nenhuma fonte externa distribuída.

## Teste de internet

Em Sistema > Rede, pressione BACK, escolha Testar HTTPS (Open-Meteo) e confirme com A. B cancela. O teste consulta o DNS do console e envia somente os cabeçalhos de uma requisição HEAD para api.open-meteo.com, sem localização ou credenciais. O host precisa estar em infinity360-store-hosts.txt e o pacote precisa conter cacert.pem.

HTTPS OK indica que o servidor respondeu por uma conexão com certificado validado. HTTP 4xx e 5xx indicam recusa da requisição ou erro do serviço. O teste não verifica Xbox Live, a autorização de canais IPTV ou a disponibilidade de outros servidores.
