#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
短链接服务API测试脚本

由于环境限制无法直接编译运行C++程序，这个脚本模拟了API接口的调用方式，
展示了如何使用服务的各个功能端点。

在实际服务运行后，你可以直接运行此脚本来测试API。
"""

import json
import time
import requests
from typing import Dict, Any, Optional

BASE_URL = "http://localhost:8080"


def print_separator():
    """打印分隔线"""
    print("=" * 60)


def test_create_shortlink(long_url: str, custom_alias: Optional[str] = None, expire_seconds: Optional[int] = None) -> Dict[str, Any]:
    """
    测试创建短链接
    
    Args:
        long_url: 原始长链接
        custom_alias: 自定义别名（可选）
        expire_seconds: 过期时间（秒，可选）
    
    Returns:
        响应结果
    """
    print_separator()
    print(f"测试创建短链接: {long_url}")
    if custom_alias:
        print(f"自定义别名: {custom_alias}")
    if expire_seconds:
        print(f"过期时间: {expire_seconds}秒")
    
    url = f"{BASE_URL}/api/v1/shorten"
    payload = {"long_url": long_url}
    
    if custom_alias:
        payload["custom_alias"] = custom_alias
    if expire_seconds is not None:
        payload["expire_seconds"] = expire_seconds
    
    try:
        response = requests.post(url, json=payload)
        response.raise_for_status()
        result = response.json()
        print(f"响应状态码: {response.status_code}")
        print(f"响应内容: {json.dumps(result, indent=2, ensure_ascii=False)}")
        return result
    except requests.exceptions.RequestException as e:
        print(f"请求失败: {str(e)}")
        print("注意：请确保服务已启动并在端口8080运行")
        return {"error": str(e)}


def test_redirect(short_code: str):
    """
    测试短链接重定向
    
    Args:
        short_code: 短链接代码
    """
    print_separator()
    print(f"测试短链接重定向: {short_code}")
    
    url = f"{BASE_URL}/s/{short_code}"
    
    try:
        # 不跟随重定向，只检查Location头
        response = requests.get(url, allow_redirects=False)
        print(f"响应状态码: {response.status_code}")
        
        if response.status_code == 302:
            location = response.headers.get("Location")
            print(f"重定向目标: {location}")
        else:
            print(f"响应内容: {response.text}")
    except requests.exceptions.RequestException as e:
        print(f"请求失败: {str(e)}")


def test_stats(link_id: str):
    """
    测试获取链接统计信息
    
    Args:
        link_id: 链接ID
    """
    print_separator()
    print(f"测试获取链接统计: {link_id}")
    
    url = f"{BASE_URL}/api/v1/links/{link_id}/stats"
    
    try:
        response = requests.get(url)
        response.raise_for_status()
        result = response.json()
        print(f"响应状态码: {response.status_code}")
        print(f"响应内容: {json.dumps(result, indent=2, ensure_ascii=False)}")
    except requests.exceptions.RequestException as e:
        print(f"请求失败: {str(e)}")


def test_disable(link_id: str):
    """
    测试禁用链接
    
    Args:
        link_id: 链接ID
    """
    print_separator()
    print(f"测试禁用链接: {link_id}")
    
    url = f"{BASE_URL}/api/v1/links/{link_id}/disable"
    
    try:
        response = requests.post(url)
        response.raise_for_status()
        result = response.json()
        print(f"响应状态码: {response.status_code}")
        print(f"响应内容: {json.dumps(result, indent=2, ensure_ascii=False)}")
    except requests.exceptions.RequestException as e:
        print(f"请求失败: {str(e)}")


def test_health_check():
    """
    测试健康检查接口
    """
    print_separator()
    print("测试健康检查接口")
    
    url = f"{BASE_URL}/api/v1/health"
    
    try:
        response = requests.get(url)
        print(f"响应状态码: {response.status_code}")
        print(f"响应内容: {response.text}")
    except requests.exceptions.RequestException as e:
        print(f"请求失败: {str(e)}")


def main():
    """
    主测试函数
    """
    print("短链接服务API测试脚本")
    print("===================")
    print(f"目标服务地址: {BASE_URL}")
    
    # 首先测试健康检查
    test_health_check()
    
    # 测试创建短链接（自动生成code）
    result1 = test_create_shortlink(
        long_url="https://www.example.com/very/long/path/to/something",
        expire_seconds=86400  # 1天
    )
    
    if "id" in result1 and "short_code" in result1:
        link_id1 = result1["id"]
        short_code1 = result1["short_code"]
        
        # 测试重定向
        test_redirect(short_code1)
        
        # 等待一下再查看统计
        time.sleep(1)
        test_stats(link_id1)
        
        # 测试创建带自定义别名的短链接
        result2 = test_create_shortlink(
            long_url="https://www.github.com",
            custom_alias="github",
            expire_seconds=0  # 永不过期
        )
        
        if "id" in result2 and "short_code" in result2:
            link_id2 = result2["id"]
            
            # 测试禁用链接
            test_disable(link_id2)
            
            # 测试禁用后的访问
            test_redirect(result2["short_code"])
    
    print_separator()
    print("测试完成！")
    print("注意：")
    print("1. 如果遇到'Connection refused'错误，请确认服务是否已启动")
    print("2. 确保服务运行在默认端口8080")
    print("3. 完整功能需要在有C++编译环境的系统上编译运行服务")


if __name__ == "__main__":
    main()
