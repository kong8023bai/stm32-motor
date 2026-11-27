#include "can_app.h"
#include "motor.h"
#include "pid.h"

extern CAN_HandleTypeDef hcan;

#define ID_FEEDBACK        0x201U
#define ID_CMD             0x101U
#define	ID_PARAM           0x102U
#define	ID_PARAM_ECHO           0x202U
#define FEEDBACK_PERIOD_MS 100U
#define CMD_TIMEOUT_MS     500U

#define PARAM_GUARD        0xA5U
#define PARAM_SCALE        1000.0f

#define PID_KP_MAX         10.0f                
#define PID_KI_MAX         2.0f
#define PID_KD_MAX         5.0f

static CAN_TxHeaderTypeDef s_tx_hdr;
static CAN_RxHeaderTypeDef s_rx_hdr;
static uint8_t  s_tx_buf[8];
static uint8_t  s_rx_buf[8];

static volatile uint16_t s_rx_ok = 0;        /* 收到的 0x101 命令帧数  */
static volatile uint16_t s_tx_ok = 0;        /* 发出的 0x201 反馈帧数  */
static uint32_t s_last_send_tick = 0;
static volatile uint32_t s_last_rx_tick = 0;
static volatile uint8_t  s_have_cmd = 0;     /* 上位机是否在线（已发过命令且未超时） */
static volatile uint8_t  s_timeout  = 0;     /* 曾经失联过（状态位 bit1 用） */
static uint8_t  s_seq = 0;
static volatile uint8_t s_param_echo=0;

/* ---------------------------------------------------------------
 *  初始化：过滤器 -> Start -> 激活 RX0 中断（顺序不能换）
 * --------------------------------------------------------------- */
void CAN_App_Init(void)
{
    CAN_FilterTypeDef f = {0};

    f.FilterBank           = 0;
    f.FilterMode           = CAN_FILTERMODE_IDMASK;
    f.FilterScale          = CAN_FILTERSCALE_32BIT;
    f.FilterIdHigh         = 0x0000;
    f.FilterIdLow          = 0x0000;
    f.FilterMaskIdHigh     = 0x0000;    /* mask=0 -> 全部放行，ID 判断放到回调里 */
    f.FilterMaskIdLow      = 0x0000;
    f.FilterFIFOAssignment = CAN_RX_FIFO0;
    f.FilterActivation     = ENABLE;

    if (HAL_CAN_ConfigFilter(&hcan, &f) != HAL_OK) Error_Handler();
    if (HAL_CAN_Start(&hcan) != HAL_OK)            Error_Handler();
    if (HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
        Error_Handler();

    s_last_send_tick = HAL_GetTick();
}

/* ---------------------------------------------------------------
 *  上报反馈帧 0x201
 * --------------------------------------------------------------- */
static void CAN_SendFeedback(void)
{
    uint32_t mbox;
    int16_t rpm       = Motor_GetCurRpm();
    int16_t tgt       = (int16_t)g_target_rpm;
    int16_t duty_perm = (int16_t)(((int32_t)g_cur_duty * 1000) / MOTOR_ARR_MAX);

    /* 3 个发送邮箱都满就直接放弃，绝不死等（死等会把主循环卡住） */
    if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0U) return;

    s_tx_hdr.StdId              = ID_FEEDBACK;
    s_tx_hdr.ExtId              = 0;
    s_tx_hdr.IDE                = CAN_ID_STD;
    s_tx_hdr.RTR                = CAN_RTR_DATA;
    s_tx_hdr.DLC                = 8;
    s_tx_hdr.TransmitGlobalTime = DISABLE;

    /* int16 统一小端：低字节在前 */
    s_tx_buf[0] = (uint8_t)(rpm & 0xFF);
    s_tx_buf[1] = (uint8_t)((rpm >> 8) & 0xFF);
    s_tx_buf[2] = (uint8_t)(tgt & 0xFF);
    s_tx_buf[3] = (uint8_t)((tgt >> 8) & 0xFF);
    s_tx_buf[4] = (uint8_t)(duty_perm & 0xFF);
    s_tx_buf[5] = (uint8_t)((duty_perm >> 8) & 0xFF);
    s_tx_buf[6] = (uint8_t)((g_motor_run ? 0x01 : 0x00) |
                            (s_timeout  ? 0x02 : 0x00));
    s_tx_buf[7] = s_seq++;

    if (HAL_CAN_AddTxMessage(&hcan, &s_tx_hdr, s_tx_buf, &mbox) == HAL_OK)
        s_tx_ok++;
}

static void CAN_SendParamEcho(void)
{
	  uint32_t mbox;
	  int16_t kp_raw = (int16_t)(g_pid.kp * PARAM_SCALE);
    int16_t ki_raw = (int16_t)(g_pid.ki * PARAM_SCALE);
    int16_t kd_raw = (int16_t)(g_pid.kd * PARAM_SCALE);

    if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0U) return;

    s_tx_hdr.StdId              = ID_PARAM_ECHO;
    s_tx_hdr.ExtId              = 0;
    s_tx_hdr.IDE                = CAN_ID_STD;
    s_tx_hdr.RTR                = CAN_RTR_DATA;
    s_tx_hdr.DLC                = 7;
    s_tx_hdr.TransmitGlobalTime = DISABLE;

    s_tx_buf[0] = PARAM_GUARD;
    s_tx_buf[1] = (uint8_t)(kp_raw & 0xFF);
    s_tx_buf[2] = (uint8_t)((kp_raw >> 8) & 0xFF);
    s_tx_buf[3] = (uint8_t)(ki_raw & 0xFF);
    s_tx_buf[4] = (uint8_t)((ki_raw >> 8) & 0xFF);
    s_tx_buf[5] = (uint8_t)(kd_raw & 0xFF);
    s_tx_buf[6] = (uint8_t)((kd_raw >> 8) & 0xFF);

    (void)HAL_CAN_AddTxMessage(&hcan, &s_tx_hdr, s_tx_buf, &mbox);
	
}

/* ---------------------------------------------------------------
 *  收帧中断回调（覆盖 HAL 的 weak 函数，不要在 .h 里声明）
 *  只做：取帧 -> 解析 -> 写目标，耗时微秒级
 * --------------------------------------------------------------- */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan_ptr)
{
    if (hcan_ptr->Instance != CAN1) return;

    if (HAL_CAN_GetRxMessage(hcan_ptr, CAN_RX_FIFO0, &s_rx_hdr, s_rx_buf) != HAL_OK)
        return;

    if (s_rx_hdr.StdId == ID_CMD &&
        s_rx_hdr.IDE   == CAN_ID_STD &&
        s_rx_hdr.RTR   == CAN_RTR_DATA &&
        s_rx_hdr.DLC  >= 3)
    {
        int16_t t = (int16_t)((uint16_t)s_rx_buf[0] |
                              ((uint16_t)s_rx_buf[1] << 8));

        if (t < 0)             t = 0;
        if (t > TARGET_MAX)    t = TARGET_MAX;      /* main.h: 6500 */

        g_target_rpm = t;
        g_motor_run  = (s_rx_buf[2] != 0) ? 1 : 0;

        s_last_rx_tick = HAL_GetTick();
        s_have_cmd     = 1;
        s_timeout      = 0;
        s_rx_ok++;
    }
		  else if (s_rx_hdr.StdId == ID_PARAM &&
             s_rx_hdr.IDE   == CAN_ID_STD &&
             s_rx_hdr.RTR   == CAN_RTR_DATA &&
             s_rx_hdr.DLC  >= 7)
    {
        /* 1. 保护字不对 -> 假装没听见（不回读、不报错） */
        if (s_rx_buf[0] != PARAM_GUARD) return;

        /* 2. 拼三个 int16（小端），和 0x101 拼目标转速同一个写法 */
        int16_t kp_raw = (int16_t)((uint16_t)s_rx_buf[1] |
                                   ((uint16_t)s_rx_buf[2] << 8));
        int16_t ki_raw = (int16_t)((uint16_t)s_rx_buf[3] |
                                   ((uint16_t)s_rx_buf[4] << 8));
        int16_t kd_raw = (int16_t)((uint16_t)s_rx_buf[5] |
                                   ((uint16_t)s_rx_buf[6] << 8));

        /* 3. 定点 -> 浮点，写进临时变量（不在中断里直接改 g_pid） */
        float kp = (float)kp_raw / PARAM_SCALE;
        float ki = (float)ki_raw / PARAM_SCALE;
        float kd = (float)kd_raw / PARAM_SCALE;

        /* 4. 钳位：上位机发什么都敢收，写进系统前必须校验 */
        if (kp < 0.0f)      kp = 0.0f;
        if (kp > PID_KP_MAX) kp = PID_KP_MAX;
        if (ki < 0.0f)      ki = 0.0f;
        if (ki > PID_KI_MAX) ki = PID_KI_MAX;
        if (kd < 0.0f)      kd = 0.0f;
        if (kd > PID_KD_MAX) kd = PID_KD_MAX;

        /* 5. 写入生效 */
        g_pid.kp = kp;
        g_pid.ki = ki;
        g_pid.kd = kd;

        /* 6. 只置标志，回读放主循环发（中断里不发帧） */
        s_param_echo = 1;
    }
}



/* ---------------------------------------------------------------
 *  主循环轮询（不阻塞）：失联检测 + 100ms 上报
 * --------------------------------------------------------------- */
void CAN_App_Poll(void)
{
    uint32_t now = HAL_GetTick();

    /* 失联保护：命令过后 500ms 没有新命令 -> 清零停车。
     * 只执行一次（s_have_cmd 清零），之后旋钮重新获得控制权 */
    if (s_have_cmd && (now - s_last_rx_tick >= CMD_TIMEOUT_MS)) {
        s_have_cmd   = 0;
        s_timeout    = 1;
        g_target_rpm = 0;
        g_motor_run  = 0;
    }
		
		if (s_param_echo) {
        s_param_echo = 0;
        CAN_SendParamEcho();
    }

    if (now - s_last_send_tick >= FEEDBACK_PERIOD_MS) {
        s_last_send_tick = now;
        CAN_SendFeedback();
    }
}

uint8_t  CAN_App_IsOnline(void) { return s_have_cmd; }
uint16_t CAN_App_GetRxOk(void)  { return s_rx_ok; }
uint16_t CAN_App_GetTxOk(void)  { return s_tx_ok; }
