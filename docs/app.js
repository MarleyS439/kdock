(function () {
  const root = document.documentElement;
  const themeBtn = document.getElementById("themeToggle");
  const themeLabel = document.getElementById("themeLabel");
  const sunIcon = document.getElementById("themeIconSun");
  const moonIcon = document.getElementById("themeIconMoon");
  const langBtn = document.getElementById("langToggle");
  const langLabel = document.getElementById("langLabel");

  const previewImg = document.getElementById("previewImage");
  const lightbox = document.getElementById("lightbox");
  const lightboxImg = document.getElementById("lightboxImg");
  const lightboxClose = document.getElementById("lightboxClose");

  // English comes from the page itself; these are the texts that are not in
  // the markup, plus the Portuguese translation.
  const extra = {
    en: {
      themeLight: "Light",
      themeDark: "Dark",
      btnCopied: "Copied"
    },
    pt: {
      themeLight: "Claro",
      themeDark: "Escuro",
      btnCopied: "Copiado"
    }
  };

  const pt = {
    panelBadge: "KDE Plasma 6",
    navFeatures: "Recursos",
    navSafety: "Segurança",
    navPermissions: "Permissões",
    navInstall: "Instalar",
    navApps: "Mais apps",
    heroKicker: "Aplicativo para KDE Plasma 6 · v1.0.1",
    heroTitle: "Contêineres, imagens, volumes e redes Docker, direto no KDE Plasma",
    heroLead: "Um gerenciador de Docker nativo, feito com C++20, Qt 6 e Kirigami. Inicie e pare contêineres, acompanhe os logs, veja o uso de CPU e memória, baixe e execute imagens e limpe o que você não usa mais. Ele conversa com o Docker pelo comando docker comum, então usa o mesmo daemon, contexto e permissões do seu terminal.",
    ctaDownload: "Baixar",
    ctaSource: "Código-fonte",
    chipLive: "Logs, CPU e memória ao vivo",
    chipConfirm: "Pede confirmação antes de remover",
    chipTray: "Ícone na bandeja",
    tabContainers: "Contêineres",
    tabCompose: "Compose",
    tabImages: "Imagens",
    tabSystem: "Sistema",
    zoomHint: "Clique para ampliar",
    featEyebrow: "Tudo em um só lugar",
    featTitle: "O seu Docker em uma interface Kirigami limpa",
    featSub: "Projetado para parecer parte nativa do Plasma 6, respeitando tema, esquema de cores Breeze, fontes e ícones do seu desktop.",
    f1Title: "Todos os Contêineres de Relance",
    f1Desc: "Contêineres em execução, pausados, parados e criados, com imagem, status, portas publicadas e projeto do Compose, além do uso de CPU e memória ao vivo. Pesquise por nome, imagem, projeto ou ID e filtre por estado.",
    f7Title: "Stacks do Compose",
    f7Desc: "Os stacks em execução são descobertos automaticamente, ou adicione um docker-compose.yml e o KDock o lembra. Suba ou derrube um stack, inicie, pare, reinicie, baixe as imagens e acompanhe os logs de todos os serviços, com confirmação antes de remover qualquer coisa.",
    f2Title: "Ações com Um Clique",
    f2Desc: "Iniciar, parar, pausar, retomar, reiniciar e remover. Abra um shell dentro de um contêiner em execução no Konsole, abra a porta web publicada no navegador ou leia o JSON completo do docker inspect.",
    f3Title: "Logs ao Vivo",
    f3Desc: "As últimas 300 linhas e depois as novas, conforme chegam. Acompanhar mantém a visão no fim, e Copiar e Limpar estão a um clique.",
    f4Title: "Baixe & Execute Imagens",
    f4Desc: "Imagens locais com tag, tamanho e idade. Baixe com progresso e execute um contêiner com nome, portas, variáveis de ambiente, volumes, política de reinício e remoção automática (--rm).",
    f5Title: "Volumes, Redes & Limpeza",
    f5Desc: "Inspecione, remova e limpe volumes e redes não utilizados. A página Sistema mostra os detalhes do Engine e o uso de disco (docker system df), e Limpar sistema apaga contêineres parados, redes não utilizadas, imagens sem tag e cache de build, mantendo os volumes.",
    f6Title: "Em Casa no Plasma",
    f6Desc: "Visual Breeze, ícone na bandeja com o número de contêineres em execução, instância única e atualização automática a cada 5 segundos. Quando o Docker não está instalado, está parado ou sem permissão, o KDock explica o motivo.",
    safeEyebrow: "Segurança em primeiro lugar",
    safeTitle: "Poderoso, mas cuidadoso com os seus dados",
    safeSub: "Remover e limpar não podem ser desfeitos, por isso o KDock confirma que é isso mesmo que você quer.",
    p1Title: "Pergunta Antes de Perder Algo",
    p1Desc: "Todo <strong>Remover</strong> e <strong>Limpar</strong> pede confirmação antes. Um contêiner em execução só é removido à força depois da sua confirmação, remover um volume avisa que os dados serão perdidos e as redes padrão <code>bridge</code>, <code>host</code> e <code>none</code> não podem ser removidas.",
    p2Title: "As Suas Permissões, Nada Mais",
    p2Desc: "O KDock executa o comando <code>docker</code> como o seu usuário, então pode fazer exatamente o que o <code>docker</code> faz no seu terminal. A única vez que ele pede senha é em <strong>Iniciar o serviço do Docker</strong>, pelo <strong>polkit</strong>.",
    p3Title: "Nada Sai do Seu Computador",
    p3Desc: "O KDock não guarda dados próprios e não se conecta à internet; só o <code>docker pull</code> baixa algo, dos registros configurados no Docker. <strong>Abrir no navegador</strong> só abre portas <code>http://localhost</code> publicadas pelo contêiner.",
    permEyebrow: "Permissões do Docker",
    permTitle: "Permissão negada no socket do Docker?",
    permSub: "O KDock usa o mesmo acesso do seu terminal. Se lá o docker precisa de sudo, escolha uma destas opções.",
    g1Title: "Grupo docker (Mais Simples)",
    g1Desc: "Rode <code>sudo usermod -aG docker \"$USER\"</code> e depois saia e entre de novo na sessão. Quem está no grupo <code>docker</code> controla o daemon, o que <strong>equivale a acesso de root</strong>; adicione só usuários de confiança.",
    g2Title: "Docker Rootless (Mais Seguro)",
    g2Desc: "Rode o daemon com o seu próprio usuário seguindo o <a href=\"https://docs.docker.com/engine/security/rootless/\" target=\"_blank\" rel=\"noopener noreferrer\">guia do modo rootless</a> e selecione-o com <code>docker context use rootless</code>. O KDock e o terminal passam a usá-lo.",
    g3Title: "Daemon Parado",
    g3Desc: "<strong>Iniciar o serviço do Docker</strong> pede a sua senha pelo polkit e executa <code>systemctl start docker</code>. Para explorar sem Docker nenhum, <code>kdock --mock</code> abre um Docker de exemplo fictício, onde nada é executado nem alterado.",
    scrEyebrow: "Mais telas",
    scrTitle: "Veja de perto",
    scrSub: "Clique em qualquer captura para ampliar. Elas seguem o tema claro ou escuro escolhido no topo e usam os dados de exemplo embutidos.",
    winLogs: "KDock — Logs",
    winVolumes: "KDock — Volumes",
    winNetworks: "KDock — Redes",
    s1Title: "Logs ao vivo",
    s1Desc: "As novas linhas aparecem conforme o contêiner as escreve.",
    s2Title: "Volumes",
    s2Desc: "Driver e ponto de montagem, com inspecionar, remover e limpar.",
    s3Title: "Redes",
    s3Desc: "Driver e escopo; as redes padrão são identificadas e protegidas.",
    compatEyebrow: "Compatibilidade",
    compatTitle: "Feito para o Plasma 6 no Linux",
    cColComponent: "Camada / Integração",
    cColDetails: "Suporte",
    cRowDesktopLabel: "Desktop",
    cRowDesktop: "KDE Plasma 6 com Breeze e o seu esquema de cores, ou outro ambiente com as bibliotecas abaixo.",
    cRowDockerVal: "A ferramenta de linha de comando <code>docker</code> com Docker Engine, Docker rootless ou um Engine remoto configurado com <code>docker context</code>.",
    cRowDistroLabel: "Distribuições",
    cRowDistroVal: "Pacote pronto para Arch Linux e derivadas (CachyOS, EndeavourOS, Manjaro). Outras distribuições compilam o código oficial com o instalador de uma linha; ele precisa do KDE Frameworks 6.8 ou mais novo, como no Debian 13, no Ubuntu 25.04 ou mais novo e no KDE neon. O Ubuntu 24.04 é antigo demais.",
    cRowOptLabel: "Ferramentas opcionais",
    cRowOptVal: "<code>polkit</code> para iniciar o serviço do Docker pelo app e <code>konsole</code> para abrir um shell no contêiner.",
    cRowLangLabel: "Idiomas",
    cRowLangVal: "Segue o idioma do sistema: inglês e português do Brasil (<code>pt_BR</code>), 100% traduzido via KDE <code>ki18n</code>.",
    cRowLicLabel: "Licença",
    cRowLicVal: "Proprietária, de download e uso gratuitos em casa e no trabalho, em quantos computadores quiser. Não é permitido redistribuir, modificar nem vender.",
    instEyebrow: "Instalação",
    instTitle: "Baixe o KDock para o seu sistema",
    instSub: "O pacote para Arch é gerado automaticamente no GitHub Actions a cada release, com checksums SHA-256.",
    tabScript: "Instalador de uma linha",
    tabSource: "Código-fonte (CMake)",
    archNote: "O pacote não é assinado, então o pacman não consegue instalá-lo direto da URL. Baixe o pacote e o SHA256SUMS para a mesma pasta, confira e instale o arquivo local. O Docker vem junto como dependência.",
    btnDownloadArch: "Baixar .pkg.tar.zst (v1.0.1)",
    scriptTitle: "Outras distribuições",
    scriptNote: "Baixa o código-fonte, compila o KDock e o instala para o seu usuário em <code>~/.local</code>. Ele <strong>nunca executa sudo</strong>: se faltar alguma ferramenta de compilação, mostra o comando exato de instalação para Arch, Debian/Ubuntu, Fedora ou openSUSE e para. Precisa do KDE Frameworks 6.8 ou mais novo (Debian 13, Ubuntu 25.04 ou mais novo, KDE neon); o Ubuntu 24.04 é antigo demais. Rodar de novo atualiza o KDock.",
    scriptOptions: "Acrescente <code>-s -- --dry-run</code> depois de <code>bash</code> para ver cada passo sem alterar nada, ou <code>-s -- --uninstall</code> para removê-lo.",
    srcNote: "Precisa de CMake 3.22+, Extra CMake Modules 6.8+, um compilador C++20, gettext, Qt 6.6+ e KDE Frameworks 6.8+. A licença permite compilar o código oficial, sem alterações, para uso próprio.",
    btnBuildGuide: "Guia de compilação",
    btnCopy: "Copiar",
    footLicense: "Proprietário, de uso gratuito",
    footRepo: "Repositório",
    footLicenseLink: "Licença",
    footApps: "Todos os apps",
    footNote: "O KDock é um projeto independente, não feito pelo KDE nem pela Docker, Inc. KDE® e Plasma® são marcas registradas da KDE e.V. Docker® é uma marca registrada da Docker, Inc."
  };

  // Snapshot of the English texts that ship in the markup.
  const en = {};
  document.querySelectorAll("[data-i18n]").forEach((el) => {
    en[el.getAttribute("data-i18n")] = el.textContent.trim();
  });
  document.querySelectorAll("[data-i18n-html]").forEach((el) => {
    en[el.getAttribute("data-i18n-html")] = el.innerHTML.trim();
  });
  const strings = { en: en, pt: pt };

  let currentLang = "en";
  let currentScreen = "containers";

  function resolvedDark() {
    const mode = root.getAttribute("data-theme");
    if (mode === "dark") return true;
    if (mode === "light") return false;
    return window.matchMedia && window.matchMedia("(prefers-color-scheme: dark)").matches;
  }

  function shotSrc(name) {
    return "screenshots/" + name + (resolvedDark() ? "-dark" : "") + ".png";
  }

  function syncShots() {
    document.querySelectorAll("img[data-shot]").forEach((img) => {
      const src = shotSrc(img.getAttribute("data-shot"));
      if (img.getAttribute("src") !== src) img.setAttribute("src", src);
    });
  }

  function syncThemeUI() {
    const isDark = resolvedDark();
    sunIcon.style.display = isDark ? "block" : "none";
    moonIcon.style.display = isDark ? "none" : "block";
    themeLabel.textContent = isDark ? extra[currentLang].themeLight : extra[currentLang].themeDark;
    syncShots();
  }

  function applyLang(lang) {
    currentLang = lang;
    root.setAttribute("data-lang", lang);
    root.lang = lang === "pt" ? "pt-BR" : "en";
    langLabel.textContent = lang === "pt" ? "EN" : "PT";
    const dict = strings[lang];
    document.querySelectorAll("[data-i18n]").forEach((el) => {
      const key = el.getAttribute("data-i18n");
      if (dict[key] !== undefined) el.textContent = dict[key];
    });
    document.querySelectorAll("[data-i18n-html]").forEach((el) => {
      const key = el.getAttribute("data-i18n-html");
      if (dict[key] !== undefined) el.innerHTML = dict[key];
    });
    syncThemeUI();
  }

  themeBtn.addEventListener("click", () => {
    root.setAttribute("data-theme", resolvedDark() ? "light" : "dark");
    syncThemeUI();
  });

  if (window.matchMedia) {
    window.matchMedia("(prefers-color-scheme: dark)").addEventListener("change", syncThemeUI);
  }

  langBtn.addEventListener("click", () => {
    applyLang(currentLang === "pt" ? "en" : "pt");
  });

  document.querySelectorAll(".win-tab").forEach((btn) => {
    btn.addEventListener("click", () => {
      currentScreen = btn.getAttribute("data-screen");
      document.querySelectorAll(".win-tab").forEach((b) => {
        const active = b === btn;
        b.classList.toggle("active", active);
        b.setAttribute("aria-selected", active ? "true" : "false");
      });
      previewImg.setAttribute("data-shot", currentScreen);
      syncShots();
    });
  });

  document.querySelectorAll(".inst-tab").forEach((btn) => {
    btn.addEventListener("click", () => {
      const target = btn.getAttribute("data-install");
      document.querySelectorAll(".inst-tab").forEach((b) => {
        const active = b === btn;
        b.classList.toggle("active", active);
        b.setAttribute("aria-selected", active ? "true" : "false");
      });
      document.querySelectorAll(".install-pane").forEach((pane) => {
        pane.classList.toggle("active", pane.id === "pane-" + target);
      });
    });
  });

  document.querySelectorAll(".copy-btn").forEach((btn) => {
    btn.addEventListener("click", async () => {
      const codeEl = document.getElementById(btn.getAttribute("data-copy"));
      if (!codeEl) return;
      try {
        await navigator.clipboard.writeText(codeEl.textContent.trim());
        btn.textContent = extra[currentLang].btnCopied;
        setTimeout(() => {
          btn.textContent = strings[currentLang].btnCopy;
        }, 1600);
      } catch (_) {}
    });
  });

  document.querySelectorAll(".viewport-zoom").forEach((btn) => {
    btn.addEventListener("click", () => {
      const img = btn.querySelector("img");
      lightboxImg.src = img.src;
      lightboxImg.alt = img.alt;
      lightbox.hidden = false;
    });
  });

  lightboxClose.addEventListener("click", () => {
    lightbox.hidden = true;
  });

  lightbox.addEventListener("click", (e) => {
    if (e.target === lightbox) lightbox.hidden = true;
  });

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && !lightbox.hidden) lightbox.hidden = true;
  });

  const preferred = (navigator.languages && navigator.languages[0]) || navigator.language || "en";
  applyLang(preferred.toLowerCase().startsWith("pt") ? "pt" : "en");
})();
