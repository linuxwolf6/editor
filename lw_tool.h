/*************************************************************************
** Wolf3D Legacy
** Copyright (C) 2012 by LinuxWolf - Team RayCAST
**
** This program is free software; you can redistribute it and/or
** modify it under the terms of the GNU General Public License
** as published by the Free Software Foundation; either version 2
** of the License, or (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**************************************************************************
** LinuxWolf Library for Wolf3D Legacy
*************************************************************************/

#ifndef LWLIB_TOOL_H
#define LWLIB_TOOL_H

#include <exception>
#include <functional>
#include <map>
#include "lw_edit.h"
#include "lw_gl.h"
#include "vec.h"

namespace lwlib
{
	class Img;

	class Tool
	{
	public:
		enum class WxEventCategory
		{
			GENERAL,
			UI_ENABLED,
		};
		static constexpr auto GENERAL_EVT = WxEventCategory::GENERAL;
		static constexpr auto UI_ENABLED_EVT = WxEventCategory::UI_ENABLED;

		Tool() : mStarted(false)
		{
		}

		virtual ~Tool()
		{
		}

		virtual void draw(Gl *gl) = 0;

		virtual void addToEdit(Edit *edit) = 0;

		virtual void updateEdit(Edit *edit) = 0;

		virtual void updateFrame() = 0;

		virtual void startup() { mStarted = true; }

		virtual bool requestsDefaultRun() const { return false; }

		virtual void handleEditActivation(Edit *edit) { }

		virtual void handleWxEvent(int id)
		{
			const auto &m = m_wxCommandHandlers;
			auto it = m.find(id);
			if (it != m.end())
			{
				it->second();
			}
		}

		virtual void handleWxMouseMove(int x, int y) { }

		virtual void entered() { }

		virtual void exited() { }

		bool started() const
		{
			return mStarted;
		}

		std::vector<int> flushPendingWxEvents(
			WxEventCategory category = WxEventCategory::GENERAL )
		{
			auto v = mPendingWxEvents[ category ];
			mPendingWxEvents[ category ].clear();
			return v;
		}

		template< typename TValue >
		class EventedProperty
		{
		public:
			std::pair< bool, TValue >& get() const
			{
				static std::pair< bool, TValue > s_value{};
				return s_value;
			}
		};

		template< typename TValue >
		static inline void updateEventedProperty( const TValue& value )
		{
			auto prop = EventedProperty< TValue >{};
			auto& setting = prop.get();
			setting.first = true;
			setting.second = value;
		}

		template< typename TValue >
		static inline bool flushEventedProperty( TValue& value )
		{
			auto prop = EventedProperty< TValue >{};
			auto& setting = prop.get();
			if( setting.first )
			{
				value = setting.second;
				setting = std::make_pair( false, TValue{} );
				return true;
			}
			return false;
		}

		void registerWolfRefreshCb( std::function<void()> cb )
		{
			mWolfRefreshCb = cb;
		}

	protected:
		static constexpr auto MAXWXEVENTS = 30;

		class WxEventQueueException : public std::exception
		{
		public:
			virtual const char* what() const noexcept
			{
				return "overflowed the wx event queue";
			}
		};

		void enqWxEvent( int id,
		                 WxEventCategory category = WxEventCategory::GENERAL )
		{
			if (mPendingWxEvents[ category ].size() >= MAXWXEVENTS)
				throw WxEventQueueException();
			mPendingWxEvents[ category ].push_back(id);
		}

		void enqWxEvent( std::vector< int > ids,
		                 WxEventCategory category = WxEventCategory::GENERAL )
		{
			for( auto id : ids )
			{
				enqWxEvent( id, category );
			}
		}

		void wxRefresh()
		{
			if(mWolfRefreshCb)
				mWolfRefreshCb();
		}

		using WxCommandHandler = std::function<void()>;
		using WxCommandHandlerMap = std::map<int, WxCommandHandler>;
		WxCommandHandlerMap m_wxCommandHandlers;

	private:
		bool mStarted;
		std::map< WxEventCategory, std::vector<int> > mPendingWxEvents;
		std::function<void()> mWolfRefreshCb;
	};

	typedef Tool *ToolPtr_t;

	typedef vec_t(ToolPtr_t) ToolPtrSeq_t;

	namespace ToolProperty
	{
		struct TileName
		{
			std::string m_val;
		};
	}
}

#endif
