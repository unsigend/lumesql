/* lumesql - A minimal SQL database engine in C
 * Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef LUMESQL_ERROR_H
#define LUMESQL_ERROR_H

/* Failures without an errno. Returned negated, like errno: -LUMESQL_ECORRUPT.
 * Values start above every system's errno range. */

#define LUMESQL_ESHORTREAD 10001 /* file ended before the buffer was full */
#define LUMESQL_ENOTDB 10002     /* not a lumesql database */
#define LUMESQL_ECORRUPT 10003   /* database is damaged */
#define LUMESQL_EFULL 10004      /* maximum number of pages reached */

#endif /* LUMESQL_ERROR_H */
