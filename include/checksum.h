#ifndef __CHECKSUM_H__
#define __CHECKSUM_H__


/*

 LRC（Longitudinal Redundancy Check，纵向冗余校验）
 VRC (Vertical Redundancy Check, 纵向冗余校验)
 BCC（Block Check Character)


*/
typedef unsigned char  byte_t;
typedef unsigned short half_t;
typedef unsigned int   word_t;
typedef unsigned int   cont_t;


/* 求和校验码 - 检查短数据的随机错误
 * 逐块累加, 进位截断

 适用场景
 * 数据帧, 随机误差
 * 数据初筛, 可以分布
 * 1KiB内sum1, 1page内sum2, 1MiB内sum4


 注意事项
 * 不能检测字节重排:
 * 可能出现错误抵消:
 * 进位溢出
 */

static inline byte_t _sum1(byte_t sum, byte_t *byte, cont_t cont) {
	for (cont_t i = 0; i < cont; i++)
		sum += byte[i];
	return sum;
}

static inline half_t _sum2(half_t sum, half_t *half, cont_t cont) {
	for (cont_t i = 0; i < cont; i++)
		sum += half[i];
	return sum;
}

static inline word_t _sum4(word_t sum, word_t *word, cont_t cont) {
	for (cont_t i = 0; i < cont; i++)
		sum += word[i];
	return sum;
}

/* 异或校验码 - 检查短数据的随机错误
 * 逐块异或

 适用场景
 * 数据帧, 随机误差
 * 数据初筛, 可以分布

 注意事项
 * 不能检测字节重排:
 * 可能出现错误抵消:
 * 进位溢出
 */

static inline byte_t _xor1(byte_t xor, byte_t *byte, cont_t cont) {
	for (cont_t i = 0; i < cont; i++)
		xor ^= byte[i];
	return xor;
}

static inline half_t _xor2(half_t xor, half_t *half, cont_t cont) {
	for (cont_t i = 0; i < cont; i++)
		xor ^= half[i];
	return xor;
}

static inline word_t _xor4(word_t xor, word_t *word, cont_t cont) {
	for (cont_t i = 0; i < cont; i++)
		xor ^= word[i];
	return xor;
}

/* 反码校验码 - 检查短数据的随机错误
 * 逐块累加, 进位绕回, 累加取反

 适用场景
 * 数据帧, 随机误差
 * 数据初筛, 可以分布

 注意事项
 * 不能检测字节重排:
 * 可能出现错误抵消:
 * 进位溢出
 */

static inline byte_t _net1(byte_t net, byte_t *byte, cont_t cont) {
	for (cont_t i = 0; i < cont; i++) {
		net += byte[i];
		net += (net < byte[i]);
	}
	return ~net;
}

static inline half_t _net2(half_t net, half_t *half, cont_t cont) {
	for (cont_t i = 0; i < cont; i++) {
		net += half[i];
		net += (net < half[i]);
	}
	return ~net;
}

static inline word_t _net4(word_t net, word_t *word, cont_t cont) {
	for (cont_t i = 0; i < cont; i++) {
		net += word[i];
		net += (net < word[i]);
	}
	return ~net;
}

/* 补码校验码 - 检查短数据的随机错误

 适用场景
 * 数据帧, 随机误差
 * 数据初筛, 可以分布

 注意事项
 * 不能检测字节重排:
 * 可能出现错误抵消:
 * 进位溢出
 */

#endif /* __CHECKSUM_H__ */
