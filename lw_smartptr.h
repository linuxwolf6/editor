#ifndef LWLIB_SMARTPTR_H
#define LWLIB_SMARTPTR_H

#include <cstdlib>

namespace lwlib
{
	template <typename T>
	class SmartPtr
	{
		T *impl;
		int *refCount;

		void linkTo(const SmartPtr<T> &smartPtr)
		{
			impl = smartPtr.impl;
			refCount = smartPtr.refCount;
			if (refCount != NULL)
			{
				++(*refCount);
			}
		}

		void unlink(void)
		{
			if (refCount != NULL && --(*refCount) == 0)
			{
				delete impl;
				delete refCount;
			}
		}

	public:
		SmartPtr() : impl(NULL), refCount(NULL)
		{
		}

		explicit SmartPtr(T *impl_) : impl(impl_), refCount(new int(1))
		{
		}

		~SmartPtr()
		{
			unlink();
		}

		SmartPtr(const SmartPtr<T> &smartPtr)
		{
			linkTo(smartPtr);
		}

		SmartPtr<T> &operator=(const SmartPtr<T> &smartPtr)
		{
			if (impl != smartPtr.impl)
			{
				unlink();
			}
			linkTo(smartPtr);
			return *this;
		}

		T *operator->(void)
		{
			return impl;
		}

		const T *operator->(void) const
		{
			return impl;
		}

		operator bool() const
		{
			return impl != NULL;
		}

		T *getImpl(void)
		{
			return impl;
		}

		T &operator*(void)
		{
			return *impl;
		}

		const T &operator*(void) const
		{
			return *impl;
		}
	};
}

#endif
