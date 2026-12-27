// Run with Node.js and Playwright. No local server, Xbox or Internet access required.
const { chromium } = require('playwright');
const { join } = require('node:path');
const assert = require('node:assert/strict');

async function checkDashboard(browser, width) {
  const page = await browser.newPage({viewport:{width, height:width > 800 ? 720 : 844}});
  const errors = [];
  page.setDefaultTimeout(5000);
  page.on('pageerror', error => errors.push(error.message));
  await page.route('**/*', route => {
    const url = new URL(route.request().url());
    if (url.origin !== 'https://infinity.test' ||
        !/^\/(Web\/(art\/)?[\w.-]+|IPTV\/Cloud360\/preview\/catalog.mjs)$/.test(url.pathname)) return route.abort();
    return route.fulfill({path:join(__dirname, '..', url.pathname)});
  });
  const $ = selector => page.locator(selector);
  const fits = async () => assert.ok(await page.evaluate(() => document.body.scrollWidth <= innerWidth),
      'Overflow at ' + width + 'px in ' + await page.locator('.view.active').getAttribute('id'));
  const focused = async selector => assert.ok(await $(selector).evaluate(el => el === document.activeElement), selector);
  const settings = async () => {
    await $('#guideButton').click();
    await $('#guide [data-guide=settings]').click();
  };
  await page.goto('https://infinity.test/Web/index.html');
  await page.evaluate(() => {
    localStorage.setItem('aurorax-recents','[incomplete');
    localStorage.setItem('aurorax-favorites','{}');
    localStorage.setItem('aurorax-settings',JSON.stringify({parentalPin:'1234',libraryLayout:'oops'}));
  });
  await page.reload();
  assert.equal(await page.evaluate(() => JSON.parse(localStorage.getItem('aurorax-settings')).parentalPin), undefined);
  await fits();
  await $('#recentShelf button').first().click();
  await $('#editGameCover').click();
  await page.keyboard.press('Escape');
  await focused('#recentShelf button:first-child');
  await $('#homeLibrary').click();
  await fits();
  assert.equal(await $('#gameGrid button').count(),20);
  await $('#search').fill('aCaO');
  assert.equal(await $('#gameGrid button').count(),2);
  await $('#search').fill('2007 ação');
  assert.equal(await $('#gameGrid button').count(),1);
  await $('#gameGrid button').click();
  assert.equal(await $('#modalTitle').textContent(),'Halo 3');
  await page.keyboard.press('x');
  assert.match(await $('#favorite').textContent(), /♡/);
  await page.keyboard.press('Escape');
  await focused('#gameGrid button');
  await $('#search').fill('sem resultados');
  assert.ok(await $('.library-empty').isVisible());
  await $('#resetLibrary').click();
  assert.equal(await $('#favoriteCount').textContent(),'6');
  await $('#gameGrid button').first().click();
  await $('#editGameCover').click();
  await $('#coverUrl').fill('javascript:void(0)');
  await $('#applyCover').click();
  assert.ok(await $('#coverPanel').isVisible());
  await $('#coverFile').setInputFiles(join(__dirname,'../Web/art/racing.jpg'));
  await $('#coverPreview img').waitFor();
  await $('#applyCover').click();
  await $('#gameGrid button:first-child img').waitFor();
  await settings();
  await $('#libraryLayout').selectOption('compact');
  await $('#profileName').fill('<b>Teste</b>');
  await $('#reduceMotion').check();
  await $('#saveSettings').click();
  await settings();
  await $('#profileName').fill('Cancelar');
  await page.keyboard.press('Escape');
  await page.reload();
  assert.ok(await $('body.reduce-motion #gameGrid.compact').count());
  assert.equal(await $('#profileTitle').textContent(),'<b>Teste</b>');
  await $('#homeLibrary').click();
  await fits();
  await $('#gameGrid button:first-child img').waitFor();
  assert.equal(await $('#favoriteCount').textContent(),'6');
  await page.keyboard.press('g');
  await $('#guide [data-guide=downloads]').click();
  await fits();
  assert.ok(await $('#queueEmpty').isVisible());
  await $('#queueToggle').click();
  const item = $('[data-package]').first();
  await item.click();
  await item.click();
  assert.match(await item.textContent(),/Retomar/);
  assert.equal(await $('#queueCount').textContent(),'1');
  await $('#queueToggle').click();
  assert.equal(await $('.store-item:visible').count(),1);
  await item.click();
  assert.match(await item.textContent(),/Pausar/);
  await page.waitForFunction(() => document.querySelector('#queueCount').textContent === '0',null,{timeout:10000});
  assert.match(await item.textContent(),/Instalado/);
  await page.keyboard.press('g');
  await $('#guide [data-guide=network]').click();
  assert.match(await $('#moduleNav .selected').textContent(),/rede/i);
  await fits();
  const programmes = await page.evaluate(async () => {
    const { parseXmltv, scheduleFor } = await import('/IPTV/Cloud360/preview/catalog.mjs');
    const guide = parseXmltv(`<tv>
      <programme channel="test" start="20260301203000 +0000"><title>Filme</title></programme>
      <programme channel="test" start="20260230201500 +0000"><title>Inválido</title></programme>
      <programme channel="test" start="20260301200000 +0000"><title>Jornal</title></programme>
    </tv>`);
    const { now, next } = scheduleFor({tvgId:'test'}, guide, Date.UTC(2026,2,1,20,15));
    return [guide.total, guide.invalid, now?.title, next?.title, now?.stop === next?.start];
  });
  assert.deepEqual(programmes,[2,1,'Jornal','Filme',true]);
  assert.deepEqual(errors, []);
  await page.close();
  console.log('Web + XMLTV OK at ' + width + 'px');
}

(async () => {
  const browser = await chromium.launch({executablePath:process.env.CHROMIUM_PATH});
  try {
    await Promise.all([390,1280].map(width => checkDashboard(browser,width)));
  } finally {
    await browser.close();
  }
})().catch(error => { console.error(error); process.exitCode=1; });
