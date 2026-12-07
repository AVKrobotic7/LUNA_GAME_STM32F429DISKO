/*
 * moon_collisions.h
 *
 *  Created on: 6 груд. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef INC_MOON_COLLISIONS_H_
#define INC_MOON_COLLISIONS_H_

#include <stdint.h>

void Moon_TriggerCollision1_CraterScrap(int16_t rx, int16_t ry);
void Moon_TriggerCollision4_DragonAcid(uint8_t player_rover_idx, int16_t rx, int16_t ry);
void Moon_TriggerCollision5_AsteroidLava(int16_t player_x, int16_t player_y,
                                         int16_t *rv_x, int16_t *rv_y, uint8_t *rv_alive);
void Moon_TriggerCollision2_MeteorRepair(uint8_t player_rover_idx, int16_t rx, int16_t ry);

#endif /* INC_MOON_COLLISIONS_H_ */
