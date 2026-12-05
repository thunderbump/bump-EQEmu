/*	EQEmu: EQEmulator

	Copyright (C) 2001-2026 EQEmu Development Team

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "common/event/event_loop.h"
#include "uv.h"

namespace EQ {

EventLoop& EventLoop::Get()
{
	thread_local EventLoop inst;
	return inst;
}

EventLoop::EventLoop()
	: m_loop(std::make_unique<uv_loop_t>())
{
	memset(m_loop.get(), 0, sizeof(uv_loop_t));
	uv_loop_init(m_loop.get());
}

// The loop lives in a thread_local (Get()), and glibc runs thread_local
// destructors before static ones. Static objects that still own handles, such
// as the zone's static WorldServer (~TCPConnection -> uv_close), close them
// after this runs. uv_loop_close then returns UV_EBUSY without touching the
// loop, so leak it on purpose: those later uv_close calls see valid memory and
// an open backend fd instead of a freed loop.
EventLoop::~EventLoop()
{
	if (uv_loop_close(m_loop.get()) == UV_EBUSY) {
		(void)m_loop.release();
	}
}

void EventLoop::Process()
{
	uv_run(m_loop.get(), UV_RUN_NOWAIT);
}

void EventLoop::Run()
{
	uv_run(m_loop.get(), UV_RUN_DEFAULT);
}

void EventLoop::Shutdown()
{
	uv_stop(m_loop.get());
}

} // namespace EQ
