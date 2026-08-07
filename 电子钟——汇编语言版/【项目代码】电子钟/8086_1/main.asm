ICW1    EQU   13H      ;8259控制字  
ICW2    EQU   20H  
ICW4    EQU   01H 
A8259  EQU   0C000H    ;8259地址
B8259  EQU   0C002H

DATA SEGMENT
  HOU DW 0            ;定义初始小时
  MIN DW 0            ;定义初始分钟
  SEC DW 0            ;定义初始秒
  FIXH DW 00          ;定义闹钟小时
  FIXM DW 00          ;定义闹钟分钟
  FIXS DW 10          ;定义闹钟秒
  FORM   DB 0C0H,0F9H,0A4H,0B0H,99H,92H,82H,0F8H,80H,90H,0BFH       ;共阳极数码管从1-9的段码，最后一个是‘—’的代码
  SWITCH DB 01H,02H,04H,08H,10H,20H,40H,80H                         ;对应着1-8个数码管的位码
  CHANGEPOT DW 0
  TIME DB 8 DUP(10)                                                 ;数码管显示字符存储
DATA ENDS


STACK SEGMENT STACK
      DW  1000	DUP(0)  
STACK ENDS 


CODE SEGMENT
  ASSUME CS:CODE,DS:DATA
START:
  CLI                                              ;中断关闭
  MOV AX,DATA                                      ;数据段段基址
  MOV DS,AX
  
  MOV DX,8006H
  MOV AL,81H                                       ;8255控制字，AB口出、C口低位入、C口高位出，方式0
  OUT DX,AL

  MOV DX,0A006H
  MOV AL,16H                                        ;8253控制字
  OUT DX,AL
  MOV DX,0A000H
  MOV AL,100                                        ;8253计数器0的计数初值
  OUT DX,AL

  MOV DX,A8259
  MOV AL,ICW1                                       ;8259控制字ICW1
  OUT DX,AL

  MOV DX,B8259
  MOV AL,ICW2                                       ;8259控制字ICW2
  OUT DX,AL

  MOV AL,ICW4                                       ;8259控制字ICW4
  OUT DX,AL
 
  MOV AX,0
  MOV ES,AX                                          ;附加段段基址
  MOV SI,80H

  MOV AX,OFFSET HINT0
  MOV ES:[SI],AX                                     ;中断程序的偏移地址
  MOV AX,CS
  ADD SI,2
  MOV ES:[SI],AX                                     ;中断程序的段基址

  STI                                                ;中断开启

GOON:
  CALL GETTIME                                       ;显示时分秒的程序 
  CALL MODIFYTIME                                    ;改变时分秒的程序
  CALL ALARMCLOCK                                    ;判断是否到闹钟时刻的程序
  JMP GOON                                          ;一直进行上面三个程序
  
GETTIME:                                             ;显示时分秒的程序 
  MOV DI,OFFSET TIME                                 ;取存放6位所要显示的数以及两位‘—’的存储地址
  MOV SI,OFFSET HOU                                  ;取时间的存储地址
  MOV CX,3                                           ;依次得到小时的十位个位，分钟的十位个位，秒的十位个位

GETTIME1:
  MOV AX,[SI]                                        ;取所要拆分的数
  MOV BL,10
  DIV BL                                             ;除以十
  MOV [DI],AL                                        ;先存放商，也就是十位
  INC DI
  MOV [DI],AH                                        ;再存放余数，也就是个位
  ADD DI,2                                           ;中间要存放一个‘—’，所以是指向下两位
  ADD SI,2                                           ;时间分钟秒是字，要加两个地址
  LOOP GETTIME1
  
  MOV CX,8                                           ;八个数，分八次显示
  MOV SI,OFFSET TIME                                 ;取刚才得到的八位数的偏移地址
  MOV DI,OFFSET SWITCH                               ;取存放八位数码管的位码 

DISPLAY:                                             ;开始显示
  MOV AL,[SI]                                        ;取要显示的数
  MOV BX,OFFSET FORM                                 ;取存放段码的地址
  XLAT                                               ;通过查表得到段码
  MOV DX,8000H                                       ;段码输出到A口
  OUT DX,AL
  MOV AL,[DI]                                        ;位码输出到B口
  MOV DX,8002H
  OUT DX,AL
  CALL DELAY                                          ;输出完延迟一会
  MOV AL,00H                                          ;清除位码
  OUT DX,AL
  INC SI                                              ;指向下一位要显示的数
  INC DI                                              ;指向下一个位码
  LOOP DISPLAY

  RET

MODIFYTIME:                                           ;修改时分秒的子程序
  MOV DX,8004H                                        ;从C口取数据
  IN AL,DX

  TEST AL,01H                                         ;PC0位是用来切换时分秒的
  JZ CHANGE                                           ;判断是否选中切换时分秒，选中则进入等待
  JMP TEST1                                           ;否者判断是否按下增加按键

CHANGE:                                               ;切换时分秒程序
  MOV DX,8004H
  IN AL,DX
  TEST AL,01H
  JZ CHANGE                                           ;这里是等到松开才开始切换位置，保证按一次只会触发一次
  ADD CHANGEPOT,2                                     ;时分秒的地址相差2
  CMP CHANGEPOT,6                                     ;如果等于6，说明走了一轮回到小时位了
  JZ CLEARPOT
  JMP TEST1                                           ;不满足条件则判断是否按下增按钮

CLEARPOT:
  MOV CHANGEPOT,0                                     ;清零时分秒的指针，回到小时
   
TEST1:                                                ;判断是否按下增按钮
  MOV DX,8004H
  IN AL,DX
  TEST AL,02H
  JZ ADDTIME                                          ;按下则触发增加程序
  JMP TEST2                                           ;没按下则进行判断是否按下减按钮

ADDTIME:
  MOV DX,8004H
  IN AL,DX
  TEST AL,02H
  JZ ADDTIME                                           ;判断是否松开按钮，松开则继续往下
  MOV SI,OFFSET HOU                                    ;取小时的地址
  ADD SI,CHANGEPOT                                     ;和第一步得到的变址相加，得到要改变的时分秒之一的地址
  INC WORD PTR[SI]                                     ;时分秒其中之一加一
  CMP CHANGEPOT,0                                       ;判断改变的是否为小时
  JA MINSEC0

HOU0:                                                 ;是小时的情况
  CMP WORD PTR[SI],24                                 ;判断是否等于24
  JZ HOU00                                             ;等于就需要把小时清零
  JMP TEST2                                           ;不是就跳过

HOU00:                                                ;小时清零程序
  MOV WORD PTR[SI],0
  JMP TEST2

MINSEC0:                                              ;是分钟或者秒的情况
  CMP WORD PTR[SI],60                                 ;判断是否到了60
  JZ MINSEC00                                         ;到了就清零
  JMP TEST2

MINSEC00:                                             ;分钟秒的清零程序
  MOV WORD PTR[SI],0

TEST2:                                                ;判断是否按下减程序
  MOV DX,8004H
  IN AL,DX
  TEST AL,04H
  JZ SUBTIME                                           ;如果按下则静茹等待
  RET

SUBTIME:
  MOV DX,8004H
  IN AL,DX
  TEST AL,04H
  JZ SUBTIME                                           ;等待松开按键
  MOV SI,OFFSET HOU
  ADD SI,CHANGEPOT
  DEC WORD PTR[SI]                                      ;让所选择的小时分钟或者秒减一
  CMP CHANGEPOT,0
  JA MINSEC59

HOU23:                                                   ;判断减完之后是否小于0
  CMP WORD PTR[SI],0FFFFH
  JZ HOU2323
  JMP BACKGOON

HOU2323:                                                 ;小时小于0则置成23
  MOV WORD PTR[SI],23
  JMP BACKGOON

MINSEC59:
  CMP WORD PTR[SI],0FFFFH
  JZ MINSEC5959
  JMP BACKGOON

MINSEC5959:                                              ;秒或者分钟小于0则置成59
  MOV WORD PTR[SI],59

BACKGOON:
  RET

ALARMCLOCK:                                                 ;闹钟程序
  MOV AX,HOU
  CMP AX,FIXH
  JZ MINTEST                                               ;比较小时，小时相同才比较分钟
  RET

MINTEST:
  MOV AX,MIN
  CMP AX,FIXM
  JZ SECTEST                                                ;比较分钟，分钟相同才比较秒
  RET

SECTEST:
  MOV AX,SEC
  CMP AX,FIXS
  JZ ALARM                                                    ;左后比较秒钟，相同则触发闹钟程序
  RET

ALARM:                                                       ;闹钟程序，把1输出到C口PC4，让灯泡亮
  MOV DX,8004H
  MOV AL,10H
  OUT DX,AL
  RET
  

DELAY:
  PUSH CX
  MOV CX,200
DELAY1:
  LOOP DELAY1
  POP CX
  RET

HINT0:                                                        ;中断程序
  PUSH AX
  PUSH BX
  PUSH CX
  PUSH DX
  INC SEC
  CMP SEC,60                                                      ;加一后判断是否为60秒
  JZ MININC
  JMP ENDING

MININC:                                                         ;秒置0
  MOV SEC,0
  INC MIN
  CMP MIN,60
  JZ HOUINC                                                      ;分钟是否为60分
  JMP ENDING

HOUINC:                                                           ;分钟置0
  MOV MIN,0
  INC HOU
  CMP HOU,24
  JZ CLEARALL                                                      ;如果小时为24，则清零
  JMP ENDING

CLEARALL:
  MOV HOU,0

ENDING:                                                            ;中断返回，出栈
  POP DX
  POP CX
  POP BX
  POP AX
  MOV DX,A8259
  MOV AL,20H
  OUT DX,AX
  IRET

CODE ENDS
  END START