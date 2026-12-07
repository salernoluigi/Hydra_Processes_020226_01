/* 
 * This program is free software: you can redistribute it and/or modify  
 * it under the terms of the GNU General Public License as published by  
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but 
 * WITHOUT ANY WARRANTY; without even the implied warranty of 
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU 
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License 
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * Project : A_os
*/
/*
 * peltier.h
 *
 *  Created on: Nov 29, 2026
 *      Author: fil
 */

#ifndef FUNCTIONS_PELTIER_H_
#define FUNCTIONS_PELTIER_H_

extern	uint32_t	peltier_1_intensity(uint16_t	data1_val);
extern	uint32_t	peltier_2_intensity(uint16_t	data1_val);
extern	uint32_t 	peltier_1_start(uint32_t level);
extern	uint32_t 	peltier_2_start(uint32_t level);


#endif /* FUNCTIONS_PELTIER_H_ */
