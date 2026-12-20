// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>
#include "Malterlib_Thread.h"

#include <Mib/Function/Function>

namespace NMib
{
	namespace NThread
	{
		enum EThreadLocalInterfaceFlag
		{
			EThreadLocalInterfaceFlag_None
			, EThreadLocalInterfaceFlag_UseFastStorage = DMibBit(0)
#ifdef DMibPSupportAlwaysCreatedThreadLocal
			, EThreadLocalInterfaceFlag_AlwaysCreated = DMibBit(1)
#else
			, EThreadLocalInterfaceFlag_AlwaysCreated = 0
#endif
			, EThreadLocalInterfaceFlag_Inherit = DMibBit(2)
		};

		struct CThreadLocalInterface
		{
			struct CSafeAllocMemory
			{
				CSafeAllocMemory(void *_pMemory, umint _Size);

				void *m_pMemory;
				umint m_Size;
			};

			struct CSafeAlloc
			{
				CSafeAlloc(CThreadLocalInterface *_pInterface, CSafeAllocMemory const &_Memory);
				CSafeAlloc(CSafeAlloc &&_Other);
				~CSafeAlloc();
				CSafeAlloc &operator = (CSafeAlloc &&_Other);
				void f_Claim();

				CThreadLocalInterface *m_pInterface;
				CSafeAllocMemory m_Memory;
			};

			CThreadLocalInterface();
			virtual ~CThreadLocalInterface();

			virtual void f_DeleteItem(void *_pItem) = 0;
			virtual CSafeAlloc f_AllocData() = 0;
			virtual void f_FreeData(CSafeAllocMemory const &_Alloc) = 0;
			virtual void *f_CreateDataCopy(void *_pSource, void *_pMemory) = 0;
			virtual void *f_CreateDataMove(void *_pSource, void *_pMemory) = 0;
			virtual void *f_CreateData(void *_pMemory, bool _bInitial, umint _ThreadID) = 0;
#if DMibEnableSafeCheck > 0
			virtual ch8 const *f_GetName() = 0;
#endif

			EThreadLocalInterfaceFlag m_Flags;
		};

		/*¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯*\
		|	Template:			Implement thread specific storage						|
		|																				|
		|	Parameters:																	|
		|		t_CData:			This is the class you want to store an				|
		|							instance of. You have to inherit this				|
		|							class from CThreadLocal so the						|
		|																				|
		|		t_pIdentifier:		Use this to be able to store diffrent				|
		|							instances of class. Normally you would				|
		|							want to have a seprate class for every				|
		|							place you store thread specific data				|
		|							anyway.												|
		|																				|
		|	Comments:			If you want to store this as a static function			|
		|						variable or as a global variable use TAggregate			|
		|						for this. The thread storage is destroyed when			|
		|						the last instance of it goes out of scope (for every	|
		|						thread).												|
		\*_____________________________________________________________________________*/

		enum EThreadLocalFlag : int32
		{
			EThreadLocalFlag_None
			, EThreadLocalFlag_Inherit = DMibBit(0)
#ifdef DMibPSupportAlwaysCreatedThreadLocal
			, EThreadLocalFlag_AlwaysCreated = DMibBit(1)
#else
			, EThreadLocalFlag_AlwaysCreated = 0
#endif
			, EThreadLocalFlag_FastThreadLocal = DMibBit(2)
		};

		struct CThreadLocalConstructionContext
		{
			umint m_ThreadID;
		};

		template <typename t_CData, typename t_CAllocator = NMemory::CAllocator_Heap, EThreadLocalFlag t_Flags = EThreadLocalFlag_None>
		struct TCThreadLocal : private CThreadLocalInterface
		{
			TCThreadLocal();
			~TCThreadLocal();

			void f_DeleteItem(void *_pItem) override;
			CSafeAlloc f_AllocData() override;
			void f_FreeData(CSafeAllocMemory const &_Alloc) override;
			void *f_CreateDataCopy(void *_pSource, void *_pMemory) override;
			void *f_CreateDataMove(void *_pSource, void *_pMemory) override;
			void *f_CreateData(void *_pMemory, bool _bInitial, umint _ThreadID) override;

#if DMibEnableSafeCheck > 0
			ch8 const *f_GetName() override;
#endif

			void f_Destroy();
			void f_ReinitForThread();
			void f_DestroyForThread();

			DMibReturnsThreadLocal t_CData *f_Get();
			DMibReturnsThreadLocal t_CData *f_TryGet();
			DMibReturnsGivenThreadLocal t_CData *f_GetForThread(umint _ThreadID);
			DMibReturnsGivenThreadLocal t_CData *f_TryGetForThread(umint _ThreadID);
			bool f_IsValid();

			DMibReturnsThreadLocal inline_small operator t_CData * ();
			DMibReturnsThreadLocal inline_small t_CData *operator -> ();
			DMibReturnsThreadLocal inline_small t_CData &operator & ();

			static constexpr EThreadLocalFlag mc_Flags = t_Flags;

			umint m_ThreadLocalLocal;
			void *m_pStorage; // The storage that the subsystem allocated for the thread-local

		private:
			// Disable copy
			TCThreadLocal(TCThreadLocal const &_Other);
			TCThreadLocal &operator = (TCThreadLocal const &_Other);
			DMibReturnsThreadLocal inline_never t_CData *fp_GetNew();
		};

		template <typename t_CData, EThreadLocalFlag t_Flags = EThreadLocalFlag_None>
		struct TCThreadLocalDynamic : private CThreadLocalInterface
		{
			TCThreadLocalDynamic
				(
					NFunction::TCFunctionNoAlloc<CSafeAllocMemory ()> const &_fAlloc
					, NFunction::TCFunctionNoAlloc<void (CSafeAllocMemory const &_Alloc)> const &_fFree
					, NFunction::TCFunctionNoAlloc<t_CData *(t_CData *_pParent, void *_pMemory, bool _bMove)> const &_fConstruct
					, NFunction::TCFunctionNoAlloc<void (t_CData *_pData)> const &_fDestruct
				)
			;
			~TCThreadLocalDynamic();

			void f_DeleteItem(void *_pItem) override;
			CSafeAlloc f_AllocData() override;
			void f_FreeData(CSafeAllocMemory const &_Alloc) override;
			void *f_CreateDataCopy(void *_pSource, void *_pMemory) override;
			void *f_CreateDataMove(void *_pSource, void *_pMemory) override;
			void *f_CreateData(void *_pMemory, bool _bInitial, umint _ThreadID) override;
#if DMibEnableSafeCheck > 0
			ch8 const *f_GetName() override;
#endif

			void f_Destroy();
			void f_ReinitForThread();
			void f_DestroyForThread();

			DMibReturnsThreadLocal t_CData *f_Get();
			DMibReturnsThreadLocal t_CData *f_TryGet();
			DMibReturnsGivenThreadLocal t_CData *f_GetForThread(umint _ThreadID);
			DMibReturnsGivenThreadLocal t_CData *f_TryGetForThread(umint _ThreadID);
			bool f_IsValid();

			DMibReturnsThreadLocal inline_small operator t_CData * ();
			DMibReturnsThreadLocal inline_small t_CData *operator -> ();
			DMibReturnsThreadLocal inline_small t_CData &operator & ();

			static constexpr EThreadLocalFlag mc_Flags = t_Flags;

			umint m_ThreadLocalLocal;
			void *m_pStorage; // The storage that the subsystem allocated for the thread-local
			NFunction::TCFunctionNoAlloc<CSafeAllocMemory ()> m_fAlloc;
			NFunction::TCFunctionNoAlloc<void (CSafeAllocMemory const &_Alloc)> m_fFree;
			NFunction::TCFunctionNoAlloc<t_CData *(t_CData *_pParent, void *_pMemory, bool _bMove)> m_fConstruct;
			NFunction::TCFunctionNoAlloc<void (t_CData *_pData)> m_fDestruct;

		private:
			// Disable copy
			TCThreadLocalDynamic(TCThreadLocalDynamic const &_Other);
			TCThreadLocalDynamic &operator = (TCThreadLocalDynamic const &_Other);
			DMibReturnsThreadLocal inline_never t_CData *fp_GetNew();
		};
	}
}
