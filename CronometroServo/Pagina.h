#pragma once

const char PAGINA[] PROGMEM = R"HTML(<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#121513">
  <title>Cronômetro do servo</title>
  <style>
    :root {
      color-scheme: dark;
      --fundo: #121513;
      --painel: #1b201c;
      --borda: #39423a;
      --texto: #f3f5ef;
      --suave: #b3bfb2;
      --destaque: #d8fa91;
      font: 16px system-ui, sans-serif;
    }
    *, *::before, *::after { box-sizing: border-box; }
    body { margin: 0; min-height: 100vh; background: var(--fundo); color: var(--texto); }
    main { width: min(100% - 2rem, 54rem); margin: 0 auto; padding: clamp(2.5rem, 9vw, 7rem) 0 2rem; }
    header { margin-bottom: 1.75rem; }
    h1 { margin: 0; font-size: clamp(2rem, 5.5vw, 3.5rem); letter-spacing: -.055em; line-height: 1.06; }
    header p { color: var(--suave); margin: .8rem 0 0; line-height: 1.5; }
    .grade { display: grid; grid-template-columns: minmax(0, 1.25fr) minmax(0, 1fr); gap: 1rem; }
    .painel { background: var(--painel); border: 1px solid var(--borda); border-radius: 1.25rem; padding: clamp(1.15rem, 3.5vw, 2rem); }
    .relogio { display: flex; flex-direction: column; }
    .titulo, label { display: block; margin: 0; font-size: 1rem; font-weight: 650; }
    .visor { display: flex; align-items: baseline; gap: .4rem; margin: auto 0; padding: 1.15rem 0; }
    #tempo { font: 600 clamp(2.75rem, 9vw, 4.65rem)/1 ui-monospace, monospace; letter-spacing: -.09em; white-space: nowrap; }
    .unidade { color: var(--suave); }
    progress { display: block; width: 100%; height: .4rem; appearance: none; border: 0; border-radius: 1rem; overflow: hidden; background: var(--borda); }
    progress::-webkit-progress-bar { background: var(--borda); }
    progress::-webkit-progress-value { background: var(--destaque); }
    progress::-moz-progress-bar { background: var(--destaque); }
    #estado { color: var(--suave); display: flex; align-items: center; gap: .5rem; margin: .85rem 0 0; font-size: .9rem; }
    #estado::before { content: ''; width: .5rem; height: .5rem; border-radius: 50%; background: currentColor; }
    #estado[data-ativo="true"] { color: var(--destaque); }
    input, button { font: inherit; border-radius: .7rem; min-height: 3rem; }
    input { width: 100%; color: var(--texto); background: var(--fundo); border: 1px solid var(--borda); padding: .65rem .85rem; margin-top: .65rem; font: 600 1.25rem ui-monospace, monospace; }
    input[aria-invalid="true"] { border-color: #ffb5a8; }
    :focus-visible { outline: 2px solid var(--destaque); outline-offset: 3px; }
    .ajuda { color: var(--suave); font-size: .875rem; line-height: 1.5; margin: .5rem 0 1.1rem; }
    button { width: 100%; border: 1px solid transparent; background: var(--destaque); color: #1c2a10; font-weight: 750; cursor: pointer; padding: .65rem .8rem; }
    button:hover:not(:disabled) { background: #e7ffc1; }
    button:disabled { background: #313b31; color: var(--suave); cursor: default; }
    #mensagem { color: #ffb5a8; font-size: .875rem; margin: .75rem 0 0; line-height: 1.4; }
    #mensagem:empty { margin: 0; }
    @media (max-width: 40rem) { .grade { grid-template-columns: 1fr; } }
  </style>
</head>
<body>
  <main>
    <header>
      <h1>Cronômetro do servo</h1>
      <p>Acione o servo por um tempo e ele volta sozinho à posição inicial.</p>
    </header>
    <div class="grade">
      <section class="painel relogio" aria-labelledby="titulo-tempo">
        <h2 class="titulo" id="titulo-tempo">Tempo restante</h2>
        <div class="visor"><span id="tempo">0,00</span><span class="unidade">s</span></div>
        <progress id="progresso" value="0" max="1" aria-hidden="true"></progress>
        <p id="estado" role="status">Conectando ao ESP32…</p>
      </section>
      <form class="painel" id="controle" novalidate>
        <label for="segundos">Duração em segundos</label>
        <input id="segundos" name="segundos" type="text" inputmode="decimal" autocomplete="off" value="1,25" aria-describedby="ajuda mensagem">
        <p class="ajuda" id="ajuda">De 0,01 a 999,99 s. Use vírgula ou ponto.</p>
        <button id="iniciar" type="submit" disabled>Iniciar contagem</button>
        <p id="mensagem" role="alert"></p>
      </form>
    </div>
  </main>
  <script>
    const formulario = document.querySelector('#controle');
    const campo = document.querySelector('#segundos');
    const botao = document.querySelector('#iniciar');
    const visor = document.querySelector('#tempo');
    const barra = document.querySelector('#progresso');
    const indicador = document.querySelector('#estado');
    const mensagem = document.querySelector('#mensagem');

    let estado = { pronto: false, ativo: false, duracaoMs: 0 };
    let fimLocal = 0;
    let conectado = false;
    let enviando = false;
    let consultando = false;
    let versao = 0;
    let quadro = 0;

    function lerTempo(texto) {
      const valor = texto.trim();
      if (!/^(?:\d{1,3}(?:[,.]\d{1,2})?|[,.]\d{1,2})$/.test(valor)) return 0;
      const [segundos, fracao = ''] = valor.split(/[,.]/);
      return Number(segundos) * 100 + Number(fracao.padEnd(2, '0'));
    }

    function atualizarVisor() {
      const estavaAnimando = quadro !== 0;
      quadro = 0;
      const restante = estado.ativo ? Math.max(0, fimLocal - performance.now()) : 0;
      const centisegundos = Math.ceil(restante / 10);
      const texto = `${Math.floor(centisegundos / 100)},${String(centisegundos % 100).padStart(2, '0')}`;
      if (visor.textContent !== texto) visor.textContent = texto;
      barra.value = restante / (estado.duracaoMs || 1);
      if (restante > 0) quadro = requestAnimationFrame(atualizarVisor);
      else if (estavaAnimando) consultarEstado();
    }

    function atualizarControles() {
      let texto = 'Pronto para iniciar';
      if (!conectado) texto = 'Sem conexão com o ESP32';
      else if (!estado.pronto) texto = 'Controle do servo indisponível';
      else if (estado.ativo) texto = 'Em contagem';
      else if (estado.duracaoMs > 0) texto = 'Retorno acionado';
      if (indicador.textContent !== texto) indicador.textContent = texto;
      indicador.dataset.ativo = conectado && estado.ativo;
      botao.disabled = enviando || !conectado || !estado.pronto || estado.ativo;
      botao.textContent = enviando ? 'Iniciando…' : 'Iniciar contagem';
    }

    function aplicarEstado(novo) {
      estado = novo;
      fimLocal = performance.now() + novo.restanteMs;
      conectado = true;
      cancelAnimationFrame(quadro);
      quadro = 0;
      atualizarVisor();
      atualizarControles();
    }

    async function consultarEstado() {
      if (consultando || enviando) return;
      consultando = true;
      const versaoDaConsulta = versao;
      try {
        const resposta = await fetch('/api/estado', { cache: 'no-store' });
        if (!resposta.ok) throw new Error();
        const novo = await resposta.json();
        if (versaoDaConsulta === versao) aplicarEstado(novo);
      } catch {
        if (versaoDaConsulta === versao) {
          conectado = false;
          atualizarControles();
        }
      } finally {
        consultando = false;
      }
    }

    campo.addEventListener('input', () => {
      campo.removeAttribute('aria-invalid');
      mensagem.textContent = '';
    });

    formulario.addEventListener('submit', async (evento) => {
      evento.preventDefault();
      if (botao.disabled) return;
      const centisegundos = lerTempo(campo.value);
      if (centisegundos === 0) {
        mensagem.textContent = 'Digite um tempo de 0,01 a 999,99 segundos.';
        campo.setAttribute('aria-invalid', 'true');
        campo.focus();
        return;
      }

      versao++;
      enviando = true;
      mensagem.textContent = '';
      atualizarControles();
      try {
        const resposta = await fetch('/api/iniciar', {
          method: 'POST',
          body: new URLSearchParams({ centisegundos })
        });
        if (resposta.ok) aplicarEstado(await resposta.json());
        else mensagem.textContent = await resposta.text();
      } catch {
        conectado = false;
        mensagem.textContent = 'A conexão caiu. Confira o estado antes de tentar de novo.';
      } finally {
        enviando = false;
        atualizarControles();
        consultarEstado();
      }
    });

    consultarEstado();
    setInterval(consultarEstado, 1000);
    document.addEventListener('visibilitychange', () => {
      if (!document.hidden) consultarEstado();
    });
  </script>
</body>
</html>)HTML";
