# Plataforma de Sobrevivência

Jogo de plataforma 2D em C + Allegro 5.

## Build (Windows)
- Toolchain via MSYS2 UCRT64 (`C:\msys64`). A partir do PowerShell:
  `$env:MSYSTEM='UCRT64'; $env:CHERE_INVOKING='1'; & C:\msys64\usr\bin\bash.exe -lc 'make'`
- O `Makefile` rastreia headers (`-MMD -MP`), então `make` basta. `make sons` regera os `.wav` a partir de `ferramentas/gerar_sons.c`.
- Código em `src/`, objetos em `build/`. Rodar a partir da raiz do projeto (caminhos de imagem e som são relativos).
- `./jogo --mapa [fase]` exporta imagens da fase em `mapas/`.

## Convenções
- Comentários e nomes em português, no estilo do código existente (seções `// --- N. TITULO ---`).
- Valores de física/tempo são calibrados a 30 FPS: use `* DT` em movimentos e `FRAMES(n)` em timers.
- Efeitos e músicas passam por `src/audio.c` (`tocar_som`, `atualizar_musica`).
