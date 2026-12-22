module.exports = [
  {
    type: 'heading',
    defaultValue: 'NDOT-01'
  },
  {
    type: 'text',
    defaultValue: 'NDot-style dot-matrix numerals, a segmented Glyph strip, and a coarse four-dot battery indicator. Time follows your Pebble 12/24-hour setting and updates once a minute.'
  },
  {
    type: 'section',
    items: [
      {
        type: 'heading',
        defaultValue: 'Glyph strip'
      },
      {
        type: 'select',
        messageKey: 'GlyphMode',
        label: 'Strip indicates',
        defaultValue: '0',
        options: [
          { label: 'Minute progress (hour)', value: '0' },
          { label: 'Day progress', value: '1' },
          { label: 'Week progress', value: '2' },
          { label: 'Year progress', value: '3' },
          { label: 'Steps goal', value: '4' },
          { label: 'Active minutes goal', value: '5' },
          { label: 'Sleep goal (last 24h)', value: '6' }
        ]
      },
      {
        type: 'slider',
        messageKey: 'StepGoal',
        label: 'Daily step goal',
        min: 2000,
        max: 20000,
        step: 500,
        defaultValue: 8000
      },
      {
        type: 'slider',
        messageKey: 'ActiveGoal',
        label: 'Daily active minutes goal',
        min: 10,
        max: 120,
        step: 5,
        defaultValue: 30
      },
      {
        type: 'slider',
        messageKey: 'SleepGoal',
        label: 'Sleep goal (hours)',
        min: 5,
        max: 10,
        step: 1,
        defaultValue: 8
      }
    ]
  },
  {
    type: 'section',
    items: [
      {
        type: 'heading',
        defaultValue: 'Appearance'
      },
      {
        type: 'toggle',
        messageKey: 'Invert',
        label: 'White dial (black dots)',
        defaultValue: false
      },
      {
        type: 'toggle',
        messageKey: 'ShowSteps',
        label: 'Show today\'s steps',
        defaultValue: true
      }
    ]
  },
  {
    type: 'submit',
    defaultValue: 'Save'
  }
];
