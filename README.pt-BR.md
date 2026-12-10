<div align="center">
  <img src="data/io.github.marleys439.kdock.svg" width="96" height="96" alt="Ícone do KDock" />
  <h1>KDock</h1>
  <p><strong>Gerencie contêineres, imagens, volumes e redes Docker no KDE Plasma</strong></p>
  <p>
    <a href="https://github.com/MarleyS439/kdock/actions/workflows/ci.yml"><img src="https://github.com/MarleyS439/kdock/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
    <a href="https://github.com/MarleyS439/kdock/releases/latest"><img src="https://img.shields.io/github/v/release/MarleyS439/kdock" alt="Versão mais recente" /></a>
    <img src="https://img.shields.io/badge/Desktop-KDE%20Plasma%206-1D99F3.svg" alt="KDE Plasma 6" />
    <img src="https://img.shields.io/badge/Qt-6.6%2B-41CD52.svg" alt="Qt 6.6+" />
    <a href="LICENSE"><img src="https://img.shields.io/badge/Licen%C3%A7a-Propriet%C3%A1ria%2C%20uso%20gratuito-lightgrey.svg" alt="Licença: proprietária, uso gratuito" /></a>
  </p>
  <p>
    <a href="https://marleys439.github.io/kdock/"><strong>Site</strong></a> ·
    <a href="https://github.com/MarleyS439/kdock/releases/latest"><strong>Baixar</strong></a> ·
    <a href="https://marleys439.github.io/">Mais apps</a> ·
    <a href="README.md">English</a>
  </p>
</div>

---

O **KDock** é um aplicativo desktop nativo para **KDE Plasma 6** (**C++20 / Qt 6 / Kirigami / Breeze**) que gerencia o Docker do seu computador: iniciar, parar e remover contêineres, acompanhar os logs, ver o uso de CPU e memória, baixar e executar imagens e limpar volumes, redes e dados não utilizados. Ele conversa com o Docker pelo comando `docker` comum, então usa o mesmo daemon, contexto e permissões do seu terminal.

A interface segue o idioma do sistema e está disponível em **inglês** e **português do Brasil**.

## Capturas de tela

<p align="center">
  <img src="docs/screenshots/containers.png" width="49%" alt="Contêineres com uso de CPU e memória ao vivo" />
  <img src="docs/screenshots/images.png" width="49%" alt="Imagens locais com Baixar e Executar" />
  <img src="docs/screenshots/logs-dark.png" width="49%" alt="Logs do contêiner ao vivo no Breeze Escuro" />
  <img src="docs/screenshots/system-dark.png" width="49%" alt="Detalhes do Engine e uso de disco no Breeze Escuro" />
</p>

Todas as capturas usam os dados de exemplo embutidos (veja [Dados de exemplo](#dados-de-exemplo)); as versões clara e escura de cada página estão em [`docs/screenshots/`](docs/screenshots/).

## Recursos

1. **Contêineres**
   * Todos os contêineres (em execução, pausados, parados, criados) com imagem, status, portas publicadas e projeto do Compose.
   * **Uso de CPU e memória** ao vivo dos contêineres em execução, atualizado junto com a lista.
   * **Iniciar, parar, pausar/retomar, reiniciar e remover** (um contêiner em execução só é removido à força depois da sua confirmação).
   * **Logs ao vivo**: as últimas 300 linhas e depois as novas, conforme chegam, com Acompanhar, Copiar e Limpar.
   * **Abrir um shell** dentro de um contêiner em execução no Konsole (`bash`, ou `sh` quando não há bash).
   * **Abrir no navegador** a primeira porta web publicada na máquina local (`http://localhost:<porta>`).
   * **Inspecionar**: o JSON completo do `docker inspect`, com botão de copiar.
   * Pesquisa por nome, imagem, projeto do Compose ou ID, e filtro Todos / Em execução / Parados.
2. **Compose**
   * Os **stacks em execução são descobertos automaticamente** (`docker compose ls`) e agrupados com a contagem de serviços em execução/total.
   * **Adicione um `docker-compose.yml`** do disco para registrar um stack; o KDock valida o arquivo e o lembra entre sessões, para você iniciar um stack que esteja parado.
   * **Subir** (`up -d`), **Parar**, **Iniciar**, **Reiniciar** e **Down** (com uma opção de *remover volumes* que avisa que apaga dados), cada ação confirmada quando é destrutiva.
   * **Baixar as imagens** do stack inteiro (`docker compose pull`), com saída ao vivo.
   * **Logs agregados ao vivo** de todos os serviços e **Inspecionar** a configuração mesclada (`docker compose config`).
   * **Remover da lista** um stack salvo sem tocar nos contêineres.
3. **Executar um contêiner** a partir de qualquer imagem: nome, portas, variáveis de ambiente, volumes, política de reinício e remoção automática (`--rm`).
4. **Imagens**: imagens locais com tag, tamanho e idade; **baixar** com progresso; executar, inspecionar e remover.
5. **Volumes**: driver e ponto de montagem; inspecionar, remover (com aviso de que os dados serão perdidos) e limpar os volumes não utilizados.
6. **Redes**: driver e escopo; as redes padrão `bridge`, `host` e `none` são identificadas e não podem ser removidas; inspecionar, remover e limpar as redes não utilizadas.
7. **Sistema**: versão do Engine, sistema operacional, driver de armazenamento, pasta raiz do Docker, totais de contêineres, **uso de disco** (`docker system df`) e **Limpar sistema** (contêineres parados, redes não utilizadas, imagens sem tag e cache de build; os volumes são mantidos).
8. **Quando o Docker não está disponível**, o KDock explica o motivo (não instalado, sem permissão no socket, daemon parado) e oferece **Iniciar o serviço do Docker**, que executa `systemctl start docker` pelo polkit.
9. **Integração com o Plasma**: visual Breeze, ícone na bandeja do sistema com o número de contêineres em execução (clique para mostrar ou ocultar a janela; menu com Atualizar e Sair), instância única e atualização automática a cada 5 segundos.

## Instalar

### Arch Linux e derivadas (CachyOS, EndeavourOS, Manjaro)

Baixe o pacote `.pkg.tar.zst` e o `SHA256SUMS` da [versão mais recente](https://github.com/MarleyS439/kdock/releases/latest) e rode:

```bash
sha256sum -c SHA256SUMS --ignore-missing
sudo pacman -U kdock-*-x86_64.pkg.tar.zst
```

### Outras distribuições: instalador de uma linha

```bash
curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash
```

O instalador baixa o código-fonte para uma pasta temporária, confere as ferramentas de compilação, compila o KDock e o instala só para o seu usuário, em `~/.local` (sem precisar de root). Ele **nunca executa `sudo`**: se faltar algo, mostra o comando exato de instalação para Arch, Debian/Ubuntu, Fedora ou openSUSE e para. Rodar de novo atualiza o KDock. Opções (depois de `bash -s --`):

| Opção | O que faz |
| --- | --- |
| `--dry-run` | Mostra cada passo sem alterar nada |
| `--yes` | Não pede confirmação |
| `--uninstall` | Remove o que o instalador instalou |
| `--ref vX.Y.Z` | Compila uma versão específica (padrão: `main`) |
| `--prefix PASTA` | Instala em outro lugar que não `~/.local` |

```bash
curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash -s -- --dry-run
curl -fsSL https://raw.githubusercontent.com/MarleyS439/kdock/main/install.sh | bash -s -- --uninstall
```

Se `~/.local/bin` não estiver no seu `PATH`, abra o KDock pelo menu de aplicativos ou com `~/.local/bin/kdock`.

### Requisitos

* KDE Plasma 6, ou outro ambiente com Qt 6.6+ e KDE Frameworks 6.8+ (Kirigami, CoreAddons, I18n, DBusAddons, StatusNotifierItem, IconThemes, WindowSystem, qqc2-desktop-style).
* Docker com a ferramenta de linha de comando `docker` (Docker Engine, Docker rootless ou um Engine remoto configurado com `docker context`).
* Opcional: `polkit` (para iniciar o serviço do Docker pelo app) e `konsole` (para abrir um shell no contêiner).

## Uso

Abra o **KDock** pelo menu de aplicativos. A barra lateral alterna entre Contêineres, Imagens, Volumes, Redes e Sistema e mostra quantos itens cada página tem. As listas se atualizam a cada 5 segundos; o botão no rodapé da barra lateral atualiza na hora.

* Para executar um novo contêiner, use **Executar contêiner** na página Contêineres, ou **Executar** ao lado de uma imagem. Portas, variáveis e volumes são separados por vírgulas ou quebras de linha (`8080:80, 8443:443`).
* Passe o mouse sobre os botões de um contêiner para ver o que cada um faz.
* Clicar no ícone da bandeja oculta ou mostra a janela; o menu dele também tem Atualizar e Sair.

### Dados de exemplo

```bash
kdock --mock
```

Abre o KDock com um Docker de exemplo, embutido e fictício (nginx, PostgreSQL, Redis, Grafana e outros). Nada é executado e nada é alterado; as ações só mostram uma mensagem. `KDOCK_MOCK=1` faz o mesmo.

## Permissões do Docker

O KDock executa o comando `docker` como o seu usuário, então pode fazer exatamente o que o `docker` faz no seu terminal. Se o KDock disser *Permissão negada ao conectar ao socket do Docker*, escolha uma destas opções:

* **Grupo docker** (mais simples): `sudo usermod -aG docker "$USER"` e depois saia e entre de novo na sessão. Quem está no grupo `docker` controla o daemon, o que **equivale a acesso de root** na máquina; adicione só usuários de confiança.
* **Docker rootless** (mais seguro): rode o daemon com o seu próprio usuário seguindo o [guia do modo rootless](https://docs.docker.com/engine/security/rootless/) e selecione-o com `docker context use rootless`, para que o KDock e o terminal o usem automaticamente.

Se o daemon estiver parado, **Iniciar o serviço do Docker** pede a sua senha pelo polkit e executa `systemctl start docker`. O KDock nunca pede root para mais nada.

## Notas de segurança

* O KDock não guarda dados próprios e não se conecta à internet; ele só executa comandos `docker` (o `docker pull` baixa dos registros configurados no Docker).
* **Remover** e **Limpar** não podem ser desfeitos. Remover um volume apaga os dados dele; o KDock pede confirmação antes.
* As variáveis de ambiente digitadas em *Executar contêiner* são passadas ao `docker run` como argumentos e ficam guardadas na configuração do contêiner, onde o **Inspecionar** as mostra. Evite digitar segredos ali; use Docker secrets ou um arquivo de variáveis.
* **Abrir no navegador** só abre endereços `http://localhost:<porta>` de portas publicadas pelo contêiner.

## Compilar a partir do código

Dependências de compilação: CMake ≥ 3.22, Extra CMake Modules ≥ 6.8, um compilador C++20, `gettext`, Qt ≥ 6.6 (`Core`, `Gui`, `Widgets`, `Qml`, `Quick`, `QuickControls2`, `DBus`, `Test`) e KDE Frameworks ≥ 6.8 (`CoreAddons`, `I18n`, `DBusAddons`, `StatusNotifierItem`, `IconThemes`, `WindowSystem`, `Kirigami`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build -j
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
cmake --install build
```

A licença permite compilar o código-fonte oficial, sem alterações, para uso próprio.

* `tools/update-translations.sh` extrai os textos do código C++ e QML para `po/kdock.pot` e os mescla em `po/pt_BR/kdock.po`.
* `tools/screenshots.sh` gera de novo as imagens de `docs/screenshots/` a partir dos dados de exemplo, em Breeze Claro e Breeze Escuro, sem mexer nas suas configurações (`KDOCK_SCREENSHOT`, `KDOCK_SCREENSHOT_SECTION`, `KDOCK_SCREENSHOT_SIZE` e `KDOCK_SCREENSHOT_DELAY` controlam a captura).

## Integração contínua

* **CI** (`.github/workflows/ci.yml`): a cada push e pull request, compila num contêiner Arch Linux, roda os testes (`QT_QPA_PLATFORM=offscreen`), valida o metainfo, o `.desktop`, as traduções e os scripts de shell, e confere o cabeçalho de licença de cada arquivo de código.
* **Release** (`.github/workflows/release.yml`): ao enviar uma tag `vX.Y.Z`, confere se a versão é a mesma em `CMakeLists.txt`, `packaging/PKGBUILD` e no metainfo, gera o pacote Arch a partir da tag com o `packaging/PKGBUILD` (incluindo os testes) e publica o pacote e o `SHA256SUMS` na release, com as notas de `.github/release-notes/vX.Y.Z.md`.

Para lançar uma versão: atualize a versão nesses três arquivos, escreva as notas, faça o commit e rode `git tag -a vX.Y.Z -m "KDock X.Y.Z" && git push origin main vX.Y.Z`.

## Licença

Copyright © 2026 MarleyS439. Todos os direitos reservados.

O KDock é **software proprietário**. Qualquer pessoa, inclusive empresas, pode baixar as versões oficiais e instalá-las e usá-las de graça, em quantos computadores quiser. **Não** é permitido redistribuí-lo (inclusive no AUR, no Flathub ou em lojas de aplicativos), vendê-lo, modificá-lo, criar versões derivadas nem reaproveitar o código em outros projetos sem permissão por escrito. O código-fonte é público apenas para consulta e auditoria de segurança. Veja os termos completos em [LICENSE](LICENSE) (há uma tradução para o português no mesmo arquivo; em caso de divergência, vale a versão em inglês); para pedir outras permissões, abra uma issue.

Docker é uma marca da Docker, Inc.; o KDock não tem vínculo com a Docker, Inc. nem é endossado por ela. As bibliotecas de terceiros usadas pelo KDock (Qt, KDE Frameworks) continuam sob as próprias licenças. Veja [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
