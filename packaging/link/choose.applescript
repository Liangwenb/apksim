try
    repeat
        set chosen to choose file with prompt "选择可信的 .apk 文件。模拟器默认授予应用声明的运行时权限。"
        set apkPath to POSIX path of chosen
        ignoring case
            if apkPath ends with ".apk" then return apkPath
        end ignoring
        display dialog "请选择后缀为 .apk 的文件。" buttons {"取消", "重新选择"} default button 2 cancel button 1
    end repeat
on error number -128
    return ""
end try
