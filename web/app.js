(() => {
  // Mobile nav toggle
  const menuToggle = document.getElementById('menuToggle');
  const navLinks = document.getElementById('navLinks');
  if (menuToggle && navLinks) {
    menuToggle.addEventListener('click', () => {
      const open = navLinks.classList.toggle('open');
      menuToggle.setAttribute('aria-expanded', open ? 'true' : 'false');
    });
    navLinks.querySelectorAll('a').forEach((link) => {
      link.addEventListener('click', () => {
        navLinks.classList.remove('open');
        menuToggle.setAttribute('aria-expanded', 'false');
      });
    });
  }

  // Hero mode caption switcher
  const modeCaptions = {
    capture: '自动识别顶层窗口、浏览器内网页卡片与 UIA 子控件；滚动滚轮可逐级切换命中层级，方向键支持 1px 像素微调。',
    translate: '按 G 自动识别图中外文段落、采样底色擦除并按原字重/字号覆盖渲染中文；译后选区保留，随时切换译文/原图。',
    search: '按 S 一键以图搜图，悬停工具栏图标可切换 Yandex、Google Lens、Bing、百度、SauceNAO 与 Trace.moe，采用 10 分钟临时直链。',
    picker: '按 C 打开 15×9 实时像素网格放大镜，Tab 键在 HEX / HEXA / RGB / RGBA / HSL / HSLA 六种格式间切换，单击即刻复制。'
  };
  const modeCaption = document.getElementById('modeCaption');
  document.querySelectorAll('.mode-pill').forEach((pill) => {
    pill.addEventListener('click', () => {
      document.querySelectorAll('.mode-pill').forEach((p) => p.classList.remove('active'));
      pill.classList.add('active');
      const mode = pill.getAttribute('data-mode');
      if (modeCaption && mode && modeCaptions[mode]) {
        modeCaption.textContent = modeCaptions[mode];
      }
    });
  });

  // Shortcut category filter
  const shortcutItems = document.querySelectorAll('#shortcutGrid .shortcut-item');
  document.querySelectorAll('#shortcutFilters .filter-btn').forEach((btn) => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('#shortcutFilters .filter-btn').forEach((b) => b.classList.remove('active'));
      btn.classList.add('active');
      const filter = btn.getAttribute('data-filter');
      shortcutItems.forEach((item) => {
        const match = filter === 'all' || item.getAttribute('data-cat') === filter;
        item.classList.toggle('hidden', !match);
      });
    });
  });

  // Code snippet tabs & copy
  const codeDeploy = document.getElementById('codeDeploy');
  const codeBuild = document.getElementById('codeBuild');
  const copyBtn = document.getElementById('copyCodeBtn');
  document.querySelectorAll('.code-tab').forEach((tab) => {
    tab.addEventListener('click', () => {
      document.querySelectorAll('.code-tab').forEach((t) => t.classList.remove('active'));
      tab.classList.add('active');
      const target = tab.getAttribute('data-code-tab');
      if (codeDeploy && codeBuild) {
        codeDeploy.classList.toggle('hidden', target !== 'deploy');
        codeBuild.classList.toggle('hidden', target !== 'build');
      }
    });
  });
  if (copyBtn) {
    copyBtn.addEventListener('click', async () => {
      const activeBlock = document.querySelector('.code-block:not(.hidden) code');
      if (!activeBlock) return;
      try {
        await navigator.clipboard.writeText(activeBlock.textContent || '');
        copyBtn.textContent = '已复制 ✓';
        setTimeout(() => { copyBtn.textContent = '复制命令'; }, 1800);
      } catch {
        copyBtn.textContent = '请手动选中复制';
        setTimeout(() => { copyBtn.textContent = '复制命令'; }, 1800);
      }
    });
  }

  // Lightbox modal for screenshots
  const lightbox = document.getElementById('lightbox');
  const lightboxImg = document.getElementById('lightboxImg');
  const lightboxCaption = document.getElementById('lightboxCaption');
  const closeLightbox = () => {
    if (!lightbox) return;
    lightbox.classList.remove('open');
    lightbox.setAttribute('aria-hidden', 'true');
  };
  document.querySelectorAll('[data-lightbox]').forEach((el) => {
    el.addEventListener('click', () => {
      if (!lightbox || !lightboxImg) return;
      lightboxImg.src = el.getAttribute('data-lightbox') || '';
      lightboxImg.alt = el.getAttribute('data-caption') || '';
      if (lightboxCaption) {
        lightboxCaption.textContent = el.getAttribute('data-caption') || '';
      }
      lightbox.classList.add('open');
      lightbox.setAttribute('aria-hidden', 'false');
    });
  });
  document.getElementById('lightboxCloseBtn')?.addEventListener('click', closeLightbox);
  document.getElementById('lightboxCloseBackdrop')?.addEventListener('click', closeLightbox);
  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') closeLightbox();
  });
})();
