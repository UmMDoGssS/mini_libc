/** @file
 * @brief Short aliases for the memory API in `Mem.h`.
 */

#ifndef Mini__MemNoNamespaceH_
#define Mini__MemNoNamespaceH_

#include "Mem.h"

/** @copydoc Mini__MemCopy */
#define MemCopy Mini__MemCopy
/** @copydoc Mini__MemMove */
#define MemMove Mini__MemMove
/** @copydoc Mini__MemFill */
#define MemFill Mini__MemFill
/** @copydoc Mini__MemComp */
#define MemComp Mini__MemComp

/** @copydoc Mini__MemPtr */
#define MemPtr Mini__MemPtr
/** @copydoc Mini__MemAllocError */
#define MemAllocError Mini__MemAllocError
/** @copydoc Mini__MemAllocError__SizeOverflow */
#define MemAllocError__SizeOverflow Mini__MemAllocError__SizeOverflow
/** @copydoc Mini__MemAllocError__MapFailed */
#define MemAllocError__MapFailed Mini__MemAllocError__MapFailed
/** @copydoc Mini__MemAllocRes */
#define MemAllocRes Mini__MemAllocRes

/** @copydoc Mini__MemAlloc */
#define MemAlloc Mini__MemAlloc
/** @copydoc Mini__MemAllocZeroed */
#define MemAllocZeroed Mini__MemAllocZeroed
/** @copydoc Mini__MemAllocFilled */
#define MemAllocFilled Mini__MemAllocFilled
/** @copydoc Mini__MemRealloc */
#define MemRealloc Mini__MemRealloc
/** @copydoc Mini__MemFreeWithLen */
#define MemFreeWithLen Mini__MemFreeWithLen
/** @copydoc Mini__MemFree */
#define MemFree Mini__MemFree

#endif // Mini__MemNoNamespaceH_
