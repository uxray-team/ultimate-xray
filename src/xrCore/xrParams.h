#pragma once

enum ECoreParams
{
	// Core
	auto_load_arch		= 1 << 0,
	overlaypath			= 1 << 1,
	nolog				= 1 << 2,	// Отключить логирование в файл
	build				= 1 << 3,
	ebuild				= 1 << 4,

	// Engine
	xclsx               = 1 << 5,	// Отключение отрисовки красного текста в дебаге
	no_center_screen	= 1 << 6,	// Не центрировать окно при старте
	dxdebug				= 1 << 7,	// Enable DirectX debug device
	perfhud_hack        = 1 << 8,	// Принудительно активировать все рендеры
	nes_texture_storing = 1 << 9,
	noprefetch          = 1 << 10,	// Отключить префетч
	demomode			= 1 << 11,	// Проигрывание анимации деморекорда
	nosound				= 1 << 12,	// Отключить звук
	r2					= 1 << 13,	// Принудительно включить рендерер R2
	r4					= 1 << 14,	// Принудительно включить рендерер R4

	// Render
	nocolormap			= 1 << 15,
	skinw				= 1 << 16,
	disasm				= 1 << 17,	// Enable shader disasm
	nonvs				= 1 << 18,	// No nvidia depthstencil (dx9 only)
	tsh					= 1 << 19,
	noshadows			= 1 << 20,	// Отключить тени
	no_occq				= 1 << 21,	// Отключить очередь окклюзии
	nodistort			= 1 << 22,	// Отключить искажения

	// Game
	use_callstack		= 1 << 23,	// Включить вывод callstack при ошибках LUA
	debug_ge			= 1 << 24,

	// Lua
	keep_lua			= 1 << 25,	// Не выгружать Lua при смене уровней
	no_debug_panel		= 1 << 26,	// Отключить ImGui панель отладки

	// Test
	autotest			= 1 << 27,	// Прогнать N кадров без окна и записать отчёт
};

void LoadParams();