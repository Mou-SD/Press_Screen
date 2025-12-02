import pandas as pd
pd.set_option('max_colwidth',800)
pd.set_option('display.max_columns', None)
pd.set_option('display.max_rows', 100)

df = pd.read_csv(r'C:\Users\xiaofeng\Desktop\fsdownload\A0000.log')
df1 = df[df['TargetAngle']==1]
errPercent =(df1['ActualAngle']-df1['TargetAngle'])/df1['TargetAngle']*100.0
err1Perent = (df1['ExtCalibTrq']-df1['TargetAngle'])/df1['TargetAngle']*100.0
#df1.insert(loc=6, column='ErrorPercent', value=errPercent)
#df1['ErrorPercent'] = errPercent
print(errPercent.describe())
print(err1Perent.describe())
print(df1.describe())
