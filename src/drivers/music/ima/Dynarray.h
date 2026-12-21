//------------------------------------------------------------------
//
//	FILE	  : DynArray.h
//
//	PURPOSE	  : Caching dynamic arrays used everywhere.
//
//	CREATED	  : 5/1/96
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

// OURS: driver-local reconstruction of the CMoArray subset used by JukeBox.h.
// Adapted from recon/libs/misc/game/Dynarray.h (including Insert and delete).
// The May DirectEngine debug ima.dll +2e10 writes both cache words directly,
// as in the released Blood2 Misc/FastArray.h _InitArray. The two calls in
// release ima.dll +1b50/+1b67 follow the later Misc/Dynarray.h Clear/Init.
// Shogo Linux cdaudio.dll SetSize__t8CMoArray2ZPvZ12DefaultCacheUl identifies
// the cache type. Public fields inside that record are inferred, not recovered.
// Release subset. ASSERT expands to nothing in ImaMgr.h. Default cache size
// 5 is CACHE_DEFAULT_SIZE in Misc/Dynarray.h and the debug argument at +2d27.
// This private subset does not model other policies or the shared NoCache API.

#ifndef __MODYNARRAY_H__
	#define __MODYNARRAY_H__

	#include "Memory.h"

	class DefaultCache
	{
	public:
		WORD	m_CacheSize;
		WORD	m_WantedCache;
	};

	template<class T, class C=DefaultCache>
	class CMoArray
	{
		public:
							CMoArray()
							{
								Clear();
								Init();
							}
							~CMoArray() { Term(); }
			BOOL			Init(DWORD size = 0, WORD cacheSize = 5);
			void			Term() { SetSize(0); }
			BOOL			Append( const T &toAdd ) { return Insert(m_nElements, toAdd); }
			BOOL			Insert( DWORD index, const T &toInsert );
			T&				operator[]( const DWORD index ) const { return Get(index); }
			BOOL			SetSize( DWORD newSize );
			DWORD			GetSize() const { return m_nElements; }
			// Get
			T&				Get( DWORD index ) const
			{
				return m_pArray[index];
			}

	private:

			void	_InitArray( WORD wantedCache );
			void	_DeleteAndDestroyArray();
			T*		_AllocateTArray( DWORD nElements );
			void	Clear()
			{
				m_pArray = 0;
				m_nElements = 0;
				m_Cache.m_CacheSize = 0;
				m_Cache.m_WantedCache = 0;
			}

			// Member variables

			T		*m_pArray;
			DWORD	m_nElements;

			C		m_Cache;

	};

	template<class T, class C>
	BOOL CMoArray<T, C>::Init( DWORD size, WORD cacheSize )
	{
		Term();
		_InitArray(cacheSize);

		return SetSize(size);
	}

	template<class T, class C>
	BOOL CMoArray<T, C>::Insert( DWORD index, const T &toInsert )
	{
		T		*pNewArray;
		DWORD	newSize, i;

		// Create a new array (possibly).
		newSize = m_nElements + 1;

		if( m_Cache.m_CacheSize == 0 )
		{
			pNewArray = _AllocateTArray( newSize + m_Cache.m_WantedCache );
			if( !pNewArray )
				return FALSE;

			// Copy the old array into the new one, start inserting at index.
			for( i=0; i < index; i++ )
				pNewArray[i] = m_pArray[i];

			for( i=index; i < m_nElements; i++ )
				pNewArray[i+1] = m_pArray[i];

			// Free the old array and set our pointer to the new one
			if( m_pArray )
				_DeleteAndDestroyArray();

			m_Cache.m_CacheSize = m_Cache.m_WantedCache;
			m_pArray = pNewArray;
		}
		else
		{
			for( i=m_nElements; i > index; i-- )
				m_pArray[i] = m_pArray[i-1];

			m_Cache.m_CacheSize = m_Cache.m_CacheSize - 1;
		}

		++m_nElements;
		m_pArray[index] = toInsert;

		return TRUE;
	}

	template<class T, class C>
	BOOL CMoArray<T, C>::SetSize( DWORD newSize )
	{
		if( m_pArray )
			_DeleteAndDestroyArray();

		m_nElements = newSize;
		if( newSize > 0 )
		{
			m_pArray = _AllocateTArray( newSize + m_Cache.m_WantedCache );
			if( !m_pArray )
			{
				m_nElements = 0;
				m_Cache.m_CacheSize = 0;
				return FALSE;
			}

			m_Cache.m_CacheSize = m_Cache.m_WantedCache;
		}

		return TRUE;
	}

	template<class T, class C>
	void CMoArray<T, C>::_InitArray( WORD wantedCache )
	{
		m_pArray = NULL;
		m_nElements = 0;

		m_Cache.m_WantedCache = wantedCache;
		m_Cache.m_CacheSize = 0;
	}

	template<class T, class C>
	T *CMoArray<T, C>::_AllocateTArray( DWORD nElements )
	{
		T *tPtr = new T[nElements];

		return tPtr;
	}

	template<class T, class C>
	void CMoArray<T, C>::_DeleteAndDestroyArray()
	{
		delete [] m_pArray;
		m_pArray = NULL;

		m_Cache.m_CacheSize = 0;
	}

#endif
