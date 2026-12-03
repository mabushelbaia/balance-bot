// Everything about the bootcamp in one place. Edit this file, then write pages in modules/ and setup/:
// the sidebar, the Bootcamp Map, the home page, link previews, the favicon and app icons all
// follow from it. See README.md.
import type { DefaultTheme } from 'vitepress'

type Link = DefaultTheme.SidebarItem

export default {
  // Short code (link-preview chip, app name, "continue reading" cookie) and full name
  code: 'Balance',
  name: 'Balance Bot Bootcamp',

  // Where the site lives (GitHub Pages, custom domain), and the repository, for "Edit this page" links
  host: 'balance.birzeit.me',
  repo: 'mabushelbaia/balance-bot',

  // Shown on link previews and the home page
  platform: 'TM4C123 LaunchPad · arm-none-eabi-gcc · Register-level C',

  // The site colour: a darker shade for the light theme, a lighter one for the dark theme
  accent: { light: '#c2410c', dark: '#fb923c' },

  // The board pinout, one button away on every module page
  pinout: { boards: [{ key: 'launchpad', label: 'LaunchPad' }], width: 2200 } as null | { boards: { key: string; label: string }[]; width: number },

  // No manual PDF
  manual: null as string | null,

  // No analytics on this site
  analytics: null as string | null,

  // Three short cards on the home page
  features: [
    { title: 'A real robot, from bare registers', details: 'Every driver the robot needs (PWM, QEI encoders, ADC, I2C IMU and display, UART telemetry) written against the TM4C123 datasheet, no vendor library.' },
    { title: 'Every step stays in the robot', details: 'Each step adds hardware or firmware that the finished robot runs, and ends with a test that proves it works before the next step builds on it.' },
    { title: 'A build log, not a course', details: 'Written while building my own balancing robot: what worked, what broke, and the numbers measured on the way.' },
  ],

  // Steps not written yet, listed (without a link) in the Bootcamp Map
  planned: [
    { n: 1, title: 'Firmware Skeleton', topics: '80 MHz clock, 1 kHz SysTick tick, LEDs, debounced buttons, the mode menu' },
    { n: 2, title: 'Logging', topics: 'UART0 printf over USB, DWT cycle timing' },
    { n: 3, title: 'Power', topics: 'Battery, switch, 5 V buck on the carrier board; battery ADC and cutoff' },
    { n: 4, title: 'Motors', topics: 'Mount and wire the TB6612; PWM driver in millivolts with a duty cap' },
    { n: 5, title: 'Encoders', topics: 'QEI0 and QEI1; wheel position and speed' },
    { n: 6, title: 'IMU and Display', topics: 'I2C0 driver; MPU-6050 and the 1-inch OLED on one bus' },
    { n: 7, title: 'Tilt Angle', topics: 'Gyro bias, accelerometer angle, complementary filter' },
    { n: 8, title: 'Wheel Speed', topics: 'Measure the motor, then feed-forward and PI in the tick' },
    { n: 9, title: 'The Frame', topics: 'Perfboard plates on standoffs, the IMU over the axle, a kickstand, measuring the centre of mass' },
    { n: 10, title: 'Standing Up', topics: 'The balance loop on tilt angle; cut the motors past 45°' },
    { n: 11, title: 'Holding Position', topics: 'An outer wheel-speed loop that sets the target angle' },
    { n: 12, title: 'Driving', topics: 'Steering loop; remote control over Bluetooth' },
  ],

  // Sidebar, bottom: tools to install
  downloads: [
    { text: 'Arm GNU Toolchain', link: 'https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads' },
    { text: 'lm4tools (lm4flash)', link: 'https://github.com/utzig/lm4tools' },
    { text: 'tiva-c-bare starter', link: 'https://github.com/mabushelbaia/tiva-c-bare' },
  ] as Link[],

  // Sidebar, bottom: datasheets and reference manuals
  docs: [
    { text: 'TM4C123GH6PM datasheet (PDF)', link: 'https://www.ti.com/lit/ds/symlink/tm4c123gh6pm.pdf' },
    { text: 'EK-TM4C123GXL user\'s guide (PDF)', link: 'https://www.ti.com/lit/ug/spmu296/spmu296.pdf' },
  ] as Link[],
}
