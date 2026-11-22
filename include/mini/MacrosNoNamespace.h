/** @file
 * @brief Short aliases for macro helpers, tagged unions, and method tables.
 *
 * Include this header to use the short names from `Macros.h`.
 */

#ifndef Mini__MacrosNoNamespaceH_
#define Mini__MacrosNoNamespaceH_

#include "Macros.h"

/** @copydoc Mini__ConcatMacro */
#define ConcatMacro Mini__ConcatMacro
/** @copydoc Mini__StringifyMacro */
#define StringifyMacro Mini__StringifyMacro
/** @copydoc Mini__UnwrapMacro */
#define UnwrapMacro Mini__UnwrapMacro

/** @copydoc Mini__DefineSumType */
#define DefineSumType Mini__DefineSumType
/** @copydoc Mini__DefineMethods */
#define DefineMethods Mini__DefineMethods

#endif // Mini__MacrosNoNamespaceH_
